#include "timing.h"
#include "event/script_effects.h"
#include "enemy/enemy_group.h"
#include "runtime.h"
#include "motion/math.h"
#include "motion/mesh.h"
#include "draw/matrix.h"
#include "event/script_actor.h"

enum { JOINT_PERSISTENT = 1, JOINT_FOLLOW_ACTOR = 2 };
/* how many texture IDs the effect steps through, one a tick */
#define JOINT_TEXTURE_FRAMES 8
/* a texture chunk's second word keeps these flags above its texture ID */
#define JOINT_TEXTURE_FLAGS 0xe000

typedef struct {
    Task task;
    int state;
    unsigned flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *first, *second, *model;
    int texture_id;
    float frame, lifetime;
    int actor, reserved;
} JointEffect;

extern JointPoints *effect_joint_9, *effect_joint_11;
extern Vec3 effect_point_9, effect_point_11;

void init_joint_effect(JointEffect *, Vec3 *);
void update_joint_effect(JointEffect *);
void draw_joint_effect(JointEffect *);
void destroy_joint_effect(JointEffect *);
int set_joint_texture(Model *, int);
static int set_joint_mesh_texture(Mesh *, int);

void create_joint_effect_at(float x, float y, float z, int lifetime)
{
    Task *parent = find_task(TASK_CAMERA_PARENT);
    int id = find_free_script_task_id();
    Vec3 position;
    JointEffect *effect;
    position.x = x;
    position.y = y;
    position.z = z;
    effect = (JointEffect *)create_task_with_arg(
        parent, (TaskCallback)update_joint_effect,
        (TaskCallback)draw_joint_effect, (TaskInit)init_joint_effect,
        (TaskCallback)destroy_joint_effect, sizeof(JointEffect), id, &position,
        TASK_WHEN_BUSY);
    if (lifetime < 0) {
        effect->flags |= JOINT_PERSISTENT;
    }
    effect->lifetime = lifetime;
}

void create_actor_joint_effect(int actor, int lifetime)
{
    Task *parent = find_task(TASK_CAMERA_PARENT);
    int id = find_free_script_task_id();
    Vec3 position;
    JointEffect *effect;
    position.z = position.y = position.x = 0;
    effect = (JointEffect *)create_task_with_arg(
        parent, (TaskCallback)update_joint_effect,
        (TaskCallback)draw_joint_effect, (TaskInit)init_joint_effect,
        (TaskCallback)destroy_joint_effect, sizeof(JointEffect), id, &position,
        TASK_WHEN_BUSY);
    if (lifetime < 0) {
        effect->flags |= JOINT_PERSISTENT;
    }
    effect->lifetime = lifetime;
    effect->flags |= JOINT_FOLLOW_ACTOR;
    effect->actor = actor;
}

void init_joint_effect(JointEffect *effect, Vec3 *position)
{
    EnemyResources *resources;
    effect->state = SCRIPT_FX_INIT;
    effect->flags = 0;
    effect->position = *position;
    effect->rotation.x = effect->rotation.y = effect->rotation.z = 0;
    effect->scale.x = effect->scale.y = effect->scale.z = 1;
    resources = get_enemy_resources(ENEMY_CHAIN);
    if (resources) {
        EnemyPart *first = &resources->parts[4];
        EnemyPart *second = &resources->parts[5];
        effect->first = *first->model;
        effect->textures = *first->textures;
        effect->second = *second->model;
        effect->textures = *second->textures;
    } else {
        delete_task(&effect->task);
#ifdef NONMATCHING
        return;
#endif
    }
    effect->model = effect->first;
    effect->texture_id = 0;
#ifdef NONMATCHING
    /* the port keeps the 15 bits the original's rand returns, so frame stays
     * below GAME_TICKS_PER_SECOND */
    effect->frame =
        ((unsigned)rand() & 0x7fffU) / RAND_RANGE * GAME_TICKS_PER_SECOND;
#else
    effect->frame = rand() / RAND_RANGE * GAME_TICKS_PER_SECOND;
#endif
    effect->lifetime = 0;
}

void update_joint_effect(JointEffect *effect)
{
    Camera camera;
    switch (effect->state) {
    case SCRIPT_FX_INIT:
        effect->state = SCRIPT_FX_START;
        break;
    case SCRIPT_FX_START:
        effect->state = SCRIPT_FX_ANIMATE;
        break;
    case SCRIPT_FX_ANIMATE:
        if (get_scripted_camera(&camera)) {
            effect->rotation.y =
                game_angle(camera.direction.z, camera.direction.x) - 0xc000;
        }
        if ((int)effect->frame % GAME_TICKS_PER_SECOND == 0) {
            effect->model =
                effect->model == effect->first ? effect->second : effect->first;
        }
        if (++effect->texture_id >= JOINT_TEXTURE_FRAMES) {
            effect->texture_id = 0;
        }
        set_joint_texture(effect->model, effect->texture_id);
        if (effect->flags & JOINT_FOLLOW_ACTOR) {
            ScriptActor *actor = get_script_actor(effect->actor);
            if (actor) {
                motion_points(actor->model, actor->motion, actor->frame,
                              &effect_joint_11);
                motion_points(actor->model, actor->motion, actor->frame,
                              &effect_joint_9);
            }
        }
        if (!(effect->flags & JOINT_PERSISTENT)) {
            effect->lifetime -= MOTION_STEP;
            /* @bug the original tests frame, which never goes negative, so a
             * lifetime never ends the effect */
#ifdef NONMATCHING
            if (effect->lifetime < 0) {
#else
            if (effect->frame < 0) {
#endif
                effect->state = SCRIPT_FX_DELETE;
            }
        }
        break;
    case SCRIPT_FX_DELETE:
        delete_task(&effect->task);
        break;
    }
    effect->frame += MOTION_STEP;
    effect->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(effect->task.matrix));
}

static inline void draw_joint_point(JointEffect *effect, Vec3 *point)
{
    njPushMatrix(0);
    njTranslateEx(point);
    njUnitRotPortion(0);
    scale_matrix(1, -1, -1);
    njSetTexture(effect->textures);
    njCnkEasyDrawObject(effect->model);
    njPopMatrix(1);
}

void draw_joint_effect(JointEffect *effect)
{
    if (effect->flags & JOINT_FOLLOW_ACTOR) {
        ScriptActor *actor = get_script_actor(effect->actor);
        if (actor) {
            njPushMatrix(0);
            njTranslateEx(&actor->position);
            njRotateEx(&actor->rotation, 0);
            njScaleEx(&actor->scale);
            draw_joint_point(effect, &effect_point_9);
            draw_joint_point(effect, &effect_point_11);
            njPopMatrix(1);
        }
    } else {
        draw_joint_point(effect, &effect->position);
    }
}

void destroy_joint_effect(JointEffect *effect)
{
}

int set_joint_texture(Model *model, int texture_id)
{
    if (!model) {
        return 0;
    }
    do {
        set_joint_mesh_texture(model->mesh, texture_id);
        if (model->child) {
            set_joint_texture(model->child, texture_id);
        }
        model = model->sibling;
    } while (model);
    return 1;
}

/* set the texture ID of mesh's first texture chunk, which must be writable.
 * the scan steps over the null and bits chunks, 0 to 3, and material chunks
 * 17 to 23. of the strip chunks it steps over only 64 and 65. where any other
 * chunk comes before the texture chunk, this never returns */
static int set_joint_mesh_texture(Mesh *mesh, int texture_id)
{
    short *chunk;
    int type;
    if (!mesh) {
        return 0;
    }
    chunk = mesh->polygons;
    while ((type = *chunk & CHUNK_TYPE_MASK) != CHUNK_END) {
        switch (type) {
        case 0:
        case 1:
        case 2:
        case 3:
            ++chunk;
            break;
        case CHUNK_TEXTURE:
            chunk[1] &= JOINT_TEXTURE_FLAGS;
            chunk[1] |= texture_id;
            goto finished;
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 64:
        case 65: {
            int skip = chunk[1] + 1;
            ++chunk;
            chunk += skip;
            break;
        }
        }
    }
finished:
#ifdef NONMATCHING
    return 1;
#else
    /* the label needs a statement. the original returns no value here, and
     * set_joint_texture never reads one */
    ;
#endif
}
