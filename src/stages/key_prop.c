/* a key prop loops its key track, and draws only while its area is loaded */
#include "timing.h"
#include "motion/motion.h"
#include "stages/view.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "stages/object_models.h"
#include "stages/group.h"
#include "task/attract_readiness.h"
#include "stages/shibuya/spawn.h"

#define KEY_PROP_AREA 2

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model;
    TextureList *textures;
    KeyMotion *track;
    float frame;
    CollisionGroup *collision;
    Hit *hits;
    int unused_status, reserved, sound_id;
} KeyProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    KeyMotion *track;
    float frame;
} KeyPropCommand;

void init_key_prop(KeyProp *prop, StageObjectPlacement *placement);
void destroy_key_prop(KeyProp *prop);
void update_key_prop(KeyProp *prop);
void draw_key_prop(KeyProp *prop);
void prepare_key_prop(KeyProp *prop);
void init_key_prop_command(KeyProp *prop, KeyPropCommand *cmd);
void destroy_key_prop_command(KeyPropCommand *cmd);
void draw_key_prop_command(KeyPropCommand *cmd);

Task *create_key_prop(Task *parent, StageObjectPlacement *placement, int sound)
{
    KeyProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (KeyProp *)create_task_with_arg(
            parent, (TaskCallback)update_key_prop, (TaskCallback)draw_key_prop,
            (TaskInit)init_key_prop, (TaskCallback)destroy_key_prop,
            sizeof(KeyProp), id, placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

static inline void place_key_prop(KeyProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

void init_key_prop(KeyProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->placement = placement;
    prop->track = placement->data.track;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = 1;
    prop->scale.y = 1;
    prop->scale.z = 1;
    prop->frame = 0;
    prop->sound_id = 1;
    prop->unused_status = 0;

    place_key_prop(prop);
    prop->collision = create_collision_group(stage_object_collision[i]);
    njPopMatrixEx();
    prepare_key_prop(prop);
}

void destroy_key_prop(KeyProp *prop)
{
    if (prop->collision) {
        free_collision_group(prop->collision);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}

void update_key_prop(KeyProp *prop)
{
    prop->frame += MOTION_STEP;
    if (prop->frame > prop->track->frames - 1) {
        prop->frame = 0;
    }
    prepare_key_prop(prop);
}

static inline int can_draw_key_prop(void)
{
    return stage1_area_status(KEY_PROP_AREA) == AREA_READY;
}

static inline void set_key_prop_state(void)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
}

void draw_key_prop(KeyProp *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_b(&prop->position) && can_draw_key_prop()) {
        set_key_prop_state();
        njSetTexture(prop->textures);
        njCnkEasyDrawMotion(prop->model, prop->track, prop->frame);
    }
}

void prepare_key_prop(KeyProp *prop)
{
    float distance = stage_reference_distance_sq(&prop->position);
    place_key_prop(prop);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (prop->collision) {
        if (distance < PROP_HIT_DISTANCE_SQ) {
            register_group(prop->collision, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_key_prop_command,
                       (CommandInit)init_key_prop_command,
                       (CommandCallback)destroy_key_prop_command,
                       sizeof(KeyPropCommand));
    }
}

void init_key_prop_command(KeyProp *prop, KeyPropCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->track = prop->track;
    cmd->frame = prop->frame;
}

void destroy_key_prop_command(KeyPropCommand *cmd)
{
}

void draw_key_prop_command(KeyPropCommand *cmd)
{
    if (can_draw_key_prop()) {
        set_key_prop_state();
        njSetTexture(cmd->textures);
        njCnkEasyDrawMotion(cmd->model, cmd->track, cmd->frame);
    }
}
