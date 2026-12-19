/* with CREATE defined, this defines create, init and destroy. otherwise it
 * defines draw, prepare and the command callbacks */
#include "stages/directional_prop.h"

static inline void push_prop_matrix(DirectionalProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

static inline void scale(DirectionalProp *prop)
{
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

#ifdef CREATE
Task *CREATE(Task *parent, StageObjectPlacement *placement, int sound)
{
    DirectionalProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (DirectionalProp *)create_task_with_arg(
            parent, (TaskCallback)PROP(update), (TaskCallback)PROP(draw),
            (TaskInit)PROP(init), (TaskCallback)PROP(destroy),
            sizeof(DirectionalProp), id, placement, PROP_DRAW_FLAGS);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

void PROP(init)(DirectionalProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = HIT_MOTION_IDLE;
    prop->placement = placement;
#ifdef KEY_MOTION
    prop->track = placement->data.track;
#else
    prop->motion = placement->data.motion;
#endif
    prop->near_model = stage_object_models[i];
    prop->far_model = stage_object_lod_models ? stage_object_lod_models[i] : 0;
    prop->model = prop->near_model;
    prop->near_textures = stage_object_textures[i];
    prop->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[i] : 0;
    prop->textures = prop->near_textures;
    prop->lod_distance_squared = stage_object_lod_distance_squared;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = 1;
    prop->scale.y = 1;
    prop->scale.z = 1;
    prop->frame = 0;
    /* CREATE replaces this with its sound argument */
    prop->sound_id = 1;
#if TWO_WAY
    prop->sound_bank = BANK_STAGE_SHOT;
#endif
    prop->sound = 0;
    push_prop_matrix(prop);
    scale(prop);
#if GROUP_COLLISION
    prop->collision = create_collision_group(stage_object_collision[i]);
#else
    prop->collision = create_body(16, 1, 0, stage_object_collision[i]);
#endif
    njPopMatrixEx();
    PROP(prepare)(prop);
}

void PROP(destroy)(DirectionalProp *prop)
{
    if (prop->collision) {
#if GROUP_COLLISION
        free_collision_group(prop->collision);
#else
        free_body(prop->collision);
#endif
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}

#else
#define TWO_WAY_HIT_DISTANCE_SQ 1600.0F

void PROP(draw)(DirectionalProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        begin_prop_draw(&prop->task);
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        if (prop->state == HIT_MOTION_IDLE) {
            draw_visible_tree_easy(prop->model, range_a_limit);
        } else
#ifdef KEY_MOTION
            njCnkEasyDrawMotion(prop->model, prop->track, prop->frame);
#else
            draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
#endif
        end_prop_draw(&prop->task);
    }
}

static inline void save_matrix(DirectionalProp *prop)
{
    scale(prop);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
}

static inline void prepare_visible(DirectionalProp *prop, float distance)
{
    push_prop_matrix(prop);
#if !TWO_WAY
    save_matrix(prop);
#endif
    if (prop->collision) {
#if GROUP_COLLISION
        if (distance < PROP_HIT_DISTANCE_SQ) {
            register_group(prop->collision, &prop->hits, prop->task.id);
        }
#else
        if (prop->state == HIT_MOTION_IDLE &&
            distance <
                (TWO_WAY ? TWO_WAY_HIT_DISTANCE_SQ : PROP_HIT_DISTANCE_SQ)) {
            register_body(prop->collision, &prop->hits, prop->task.id);
        }
#endif
        else {
            prop->hits = 0;
        }
    }
#if TWO_WAY
    save_matrix(prop);
#endif
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)PROP(draw_command),
                       (CommandInit)PROP(init_command),
                       (CommandCallback)PROP(destroy_command),
                       sizeof(DirectionalCommand));
    }
}

void PROP(prepare)(DirectionalProp *prop)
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
#if TWO_WAY
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        prepare_visible(prop, distance);
    }
#else
    prepare_visible(prop, distance);
#endif
}

void PROP(init_command)(DirectionalProp *prop, DirectionalCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
#ifdef KEY_MOTION
    cmd->track = prop->track;
#else
    cmd->motion = prop->motion;
#endif
    cmd->frame = prop->frame;
}

void PROP(destroy_command)(DirectionalCommand *cmd)
{
    (void)cmd;
}

void PROP(draw_command)(DirectionalCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
#ifdef KEY_MOTION
    njCnkEasyDrawMotion(cmd->model, cmd->track, cmd->frame);
#else
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
#endif
}
#endif
