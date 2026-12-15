#include "timing.h"
#include "stages/models.h"
#include "stages/motion_prop.h"
#include "stages/kogane/spawn.h"

/* the prop queues its draw for replay within 50 units of the stage
 * reference. it takes hits there while it rests */
#define ACTIVE_DISTANCE_SQ 2500.0F

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    float scale;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    Motion *motion;
    float frame;
    CollisionBody *body;
    Hit *hits;
    SoundEffect *sound;
    int reserved_sound, sound_id;
} HitProp;

void init_hit_prop(HitProp *prop, StageObjectPlacement *placement);
void destroy_hit_prop(HitProp *prop);
/* a hit from the skater plays stage2_motion_1 once. the prop then holds the
 * motion's first frame, not its last */
void update_hit_prop(HitProp *prop);
void draw_hit_prop(HitProp *prop);
void prepare_hit_prop(HitProp *prop);
void init_hit_command(HitProp *prop, PropCommand *cmd);
void destroy_hit_command(PropCommand *cmd);
void draw_hit_command(PropCommand *cmd);

Task *create_stage2_hit_prop(Task *parent, StageObjectPlacement *placement,
                             int sound)
{
    HitProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (HitProp *)create_task_with_arg(
            parent, (TaskCallback)update_hit_prop, (TaskCallback)draw_hit_prop,
            (TaskInit)init_hit_prop, (TaskCallback)destroy_hit_prop,
            sizeof(HitProp), id, placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

static inline void place_hit_prop(HitProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

void init_hit_prop(HitProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = HIT_MOTION_IDLE;
    prop->placement = placement;
    prop->near_model = stage_object_models[i];
    prop->far_model = stage_object_lod_models ? stage_object_lod_models[i] : 0;
    prop->model = prop->near_model;
    prop->near_textures = stage_object_textures[i];
    prop->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[i] : 0;
    prop->textures = prop->near_textures;
    prop->lod_distance_squared = stage_object_lod_distance_squared;
    prop->motion = stage2_motion_1;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale = 1;
    prop->frame = 0;
    prop->sound_id = 1;
    prop->sound = 0;
    place_hit_prop(prop);
    prop->body = create_body(16, 1, 0, stage_object_collision[i]);
    njPopMatrixEx();
}

void destroy_hit_prop(HitProp *prop)
{
    if (prop->body) {
        free_body(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}

void update_hit_prop(HitProp *prop)
{
    switch (prop->state) {
    case HIT_MOTION_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
            prop->frame = 0;
            prop->state = HIT_MOTION_PLAY;
        }
        prepare_hit_prop(prop);
        break;
    case HIT_MOTION_PLAY:
        prop->frame += MOTION_STEP;
        if (prop->frame > prop->motion->frames - 1) {
            prop->frame = 0;
            prop->state = HIT_MOTION_HOLD;
        }
        prepare_hit_prop(prop);
        break;
    case HIT_MOTION_HOLD:
        prepare_hit_prop(prop);
        break;
    }
    if (prop->sound) {
        if (prop->sound->finished) {
            delete_task(&prop->sound->task);
            prop->sound = 0;
        } else {
            position_effect(prop->sound, &prop->position);
        }
    }
}

void draw_hit_prop(HitProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(0);
        njSetTexture(prop->textures);
        if (prop->state == HIT_MOTION_IDLE) {
            draw_visible_tree_easy(prop->model, range_a_limit);
        } else {
            draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
        }
    }
}

void prepare_hit_prop(HitProp *prop)
{
    float distance;
    if (prop->far_model) {
        if (camera_distance_squared(&prop->position) <
            prop->lod_distance_squared) {
            prop->model = prop->near_model;
            prop->textures = prop->near_textures;
        } else {
            prop->model = prop->far_model;
            prop->textures = prop->far_textures;
        }
    }

    distance = stage_reference_distance_sq(&prop->position);
    place_hit_prop(prop);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (prop->body) {
        if (prop->state == HIT_MOTION_IDLE && distance < ACTIVE_DISTANCE_SQ) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
    njPopMatrixEx();
    if (distance < ACTIVE_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_hit_command,
                       (CommandInit)init_hit_command,
                       (CommandCallback)destroy_hit_command,
                       sizeof(PropCommand));
    }
}

void init_hit_command(HitProp *prop, PropCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_hit_command(PropCommand *cmd)
{
}

void draw_hit_command(PropCommand *cmd)
{
    njControl3D(0);
    njSetTexture(cmd->textures);
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
}
