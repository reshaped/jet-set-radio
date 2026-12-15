/* an enemy effect cuts the camera to up to ENEMY_EFFECT_ACTORS actors of one
 * enemy type. one task draws them all under the scene's camera and the
 * letterbox. the game stays busy until the scene's duration, in ticks, runs
 * out */
#include "draw/chunk_light.h"
#include "event/letterbox.h"
#include "camera/camera.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "runtime.h"
#include "draw/matrix.h"
#include "archives/enemy_cache.h"
#include "motion/discrete.h"
#include "motion/shadow.h"
#include "task/queue.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound.h"
#include "sound/playback.h"
#include "enemy/enemy_group.h"

/* the tick of the scene on which its sound starts */
#define EFFECT_SOUND_TICK 15

enum EnemySceneState {
    EFFECT_START_SCENE,
    EFFECT_PLAY_SCENE,
    EFFECT_END_SCENE,
    EFFECT_CANCELLED
};

typedef struct {
    Task task;
    Vec3 *positions;
    int *yaw;
    short duration, sound_timer;
    signed char count, state;
    unsigned short type;
    Camera *camera;
    Model *model;
    TextureList *textures;
    Model *shadow;
    Motion *motion;
    unsigned frame[ENEMY_EFFECT_ACTORS];
    Model *attachment;
    TextureList *attachment_textures;
    Motion *attachment_motion;
    float attachment_frame[ENEMY_EFFECT_ACTORS];
    SoundEffect *sound;
    int sound_code;
} EnemyEffect;

void init_enemy_effect(Task *task, void *arg);
void destroy_enemy_effect(Task *task);
void update_enemy_effect(Task *task);
void draw_enemy_effect(EnemyEffect *effect);
void animate_enemy_effect(EnemyEffect *effect);

void create_enemy_effect(Task *parent, unsigned type, unsigned count,
                         EnemyEffectScene *data)
{
    EnemyEffectScene *scene = data;
    int id;
    EnemyEffect *effect;
    /* the port returns at once for a zero count or a null scene. it does too
     * for a type with no clip in enemy_effect_motions. the original tests
     * only count, after it takes an effect id. a zero count leaves that id
     * held */
#ifdef NONMATCHING
    if (!count || !scene || type >= ENEMY_EFFECT_TYPES ||
        !enemy_effect_motions[type]) {
        return;
    }
#endif
    id = allocate_effect_id();
    if (count) {
        /* the port holds count to ENEMY_EFFECT_ACTORS. the original draws
         * past frame and attachment_frame for a larger count */
#ifdef NONMATCHING
        if (count > ENEMY_EFFECT_ACTORS) {
            count = ENEMY_EFFECT_ACTORS;
        }
#endif
        effect = (EnemyEffect *)create_task_with_arg(
            parent, update_enemy_effect, (TaskCallback)draw_enemy_effect,
            init_enemy_effect, destroy_enemy_effect, sizeof(EnemyEffect), id,
            (void *)(unsigned long)type, TASK_WHEN_BUSY);
#ifdef NONMATCHING
        if (!effect || (effect->task.flags & TASK_DELETE)) {
            return;
        }
#endif
        effect->positions = scene->positions;
        effect->yaw = scene->yaw;
        effect->duration = scene->duration;
        effect->count = count;
        effect->type = type;
        effect->camera = &scene->camera;
    }
}

#ifdef NONMATCHING
static EnemyResources *effect_resources(unsigned long type)
{
    EnemyResources *resources;
    if (type >= ENEMY_EFFECT_TYPES || !enemy_effect_motions[type]) {
        return 0;
    }
    resources = get_enemy_resources(type);
    if (!resources || !resources->model || !resources->textures ||
        !resources->shadow) {
        return 0;
    }
    if (type == ENEMY_ROCKET || type == ENEMY_ROCKET_ALT) {
        EnemyPart *parts = resources->parts;
        if (!parts || resources->part_count < 2 || !parts[1].model ||
            !parts[1].textures || !parts[1].motion || !*parts[1].motion ||
            *parts[1].motion == UNUSED_MOTION || !*enemy_effect_motions[type] ||
            *enemy_effect_motions[type] == UNUSED_MOTION) {
            return 0;
        }
    }
    return resources;
}
#else
#define effect_resources get_enemy_resources
#endif

#pragma opt_propagation off
void init_enemy_effect(Task *task, void *arg)
{
    EnemyEffect *effect = (EnemyEffect *)task;
    EnemyResources *resources = effect_resources((unsigned long)arg);
    int i;
    float offset;

    if (!resources) {
        delete_task(task);
        effect->count = 0;
        effect->state = EFFECT_CANCELLED;
        return;
    }
    effect->model = *resources->model;
    effect->textures = *resources->textures;
    effect->shadow = *resources->shadow;
    effect->motion = *enemy_effect_motions[(unsigned long)arg];
    if (effect->motion == UNUSED_MOTION) {
        effect->motion = 0;
    }
    if ((unsigned long)arg == ENEMY_ROCKET ||
        (unsigned long)arg == ENEMY_ROCKET_ALT) {
        EnemyPart *parts = resources->parts;
        effect->attachment = *parts[1].model;
        effect->attachment_textures = *parts[1].textures;
        effect->attachment_motion = *parts[1].motion;
    }
    effect->state = EFFECT_START_SCENE;
    request_busy = 1;

    if (effect->motion) {
        i = 0;
        /* init runs before create_enemy_effect sets count, so every actor
         * gets a random start frame. each attachment_frame takes the same
         * fraction of the attachment's clip. stride is the byte offset of
         * entry i in frame and attachment_frame */
        if (i < ENEMY_EFFECT_ACTORS) {
            int stride = 0;
            do {
                offset = (float)rand() / RAND_RANGE;
                *(unsigned *)((char *)effect->frame + stride) =
                    offset * effect->motion->frames;
                if (effect->attachment_motion) {
                    *(float *)((char *)effect->attachment_frame + stride) =
                        offset * effect->attachment_motion->frames;
                }
                ++i;
                stride += sizeof(*effect->frame);
            } while (i < ENEMY_EFFECT_ACTORS);
        }
    }
    effect->sound_code = enemy_effect_sounds[(unsigned long)arg];
    effect->sound = 0;
    effect->sound_timer = 0;
    retain_enemy_bank((unsigned long)arg);
}

#pragma opt_propagation on
void destroy_enemy_effect(Task *task)
{
#ifdef NONMATCHING
    if (((EnemyEffect *)task)->state == EFFECT_CANCELLED) {
        free_effect_id(task->id);
        return;
    }
#endif
    request_end_busy = 1;
    free_effect_id(task->id);
    release_enemy_bank(((EnemyEffect *)task)->type);
}

void update_enemy_effect(Task *task)
{
    EnemyEffect *effect = (EnemyEffect *)task;

    switch (effect->state) {
    case EFFECT_START_SCENE:
        show_bars_at_once();
        create_camera(task);
        request_camera_settings(effect->camera);
        effect->state++;
        /* fall through */
    case EFFECT_PLAY_SCENE:
        animate_enemy_effect(effect);
        if (--effect->duration < 0) {
            effect->state++;
            hide_bars_at_once();
            delete_task(task);
        }
        break;
    case EFFECT_END_SCENE:
        animate_enemy_effect(effect);
        break;
    }
}

static inline int actor_position_offset(int i)
{
    int component = i * 2;
    component += i;
    return component * sizeof(float);
}

#pragma opt_propagation off
void draw_enemy_effect(EnemyEffect *effect)
{
    int i;
    int position_offset;

    i = 0;
    position_offset = actor_position_offset(i);
    for (; i < effect->count; position_offset += sizeof(Vec3), i++) {
        njPushMatrixEx();
        njTranslateEx((Vec3 *)((char *)effect->positions + position_offset));
        rotate_y(effect->yaw[i]);
        njSetTexture(effect->textures);
        if (effect->attachment) {
            Vec3 *points;
            motion_render_points(effect->model, effect->motion,
                                 effect->frame[i], MESH_TOON,
                                 &enemy_effect_targets);
            njSetTexture(effect->attachment_textures);
            points = enemy_effect_targets->dst;
            draw_directed_motion(effect->attachment, effect->attachment_motion,
                                 points, effect->attachment_frame[i]);
        } else if (effect->motion) {
            draw_motion_frame(effect->model, effect->motion, effect->frame[i],
                              MESH_TOON);
        } else {
            draw_toon_object(effect->model);
        }
        if (effect->shadow && effect->type != ENEMY_HELICOPTER &&
            effect->type != ENEMY_HEAVY_HELICOPTER) {
            /* @bug every actor's shadow is turned by yaw[1], where its body
             * is turned by yaw[i] */
            set_mesh_rotation(enemy_shadow_angle - effect->yaw[1]);
            draw_motion(effect->shadow, effect->motion, effect->frame[i],
                        MESH_ROTATED);
        }
        njPopMatrixEx();
    }
}

#pragma opt_propagation on
void animate_enemy_effect(EnemyEffect *effect)
{
    int i;

    if (effect->sound) {
        if (effect->sound->finished) {
            delete_task(&effect->sound->task);
            effect->sound = 0;
        } else {
            position_effect(effect->sound, effect->positions);
        }
    } else if (++effect->sound_timer == EFFECT_SOUND_TICK) {
        effect->sound = play_enemy_sound(&effect->task, effect->positions,
                                         effect->sound_code);
    }

    if (effect->motion) {
        for (i = 0; i < effect->count; i++) {
            if (++effect->frame[i] >= effect->motion->frames) {
                effect->frame[i] = 0;
            }
        }
    }
    if (effect->attachment) {
        int j;
        for (j = 0; j < effect->count; j++) {
            if (++effect->attachment_frame[j] >=
                effect->attachment_motion->frames) {
                effect->attachment_frame[j] = 0.0F;
            }
        }
    }
    effect->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(effect->task.matrix));
}
