#include "timing.h"
#include "stages/view.h"
#include "runtime.h"
#include "motion/angles.h"
#include "stages/kogane/tilt.h"
#include "draw/matrix.h"
#include "stages/kogane/spawn.h"

Task *create_stage2_tilt(Task *parent, StageObjectPlacement *placement,
                         int sound)
{
    TiltProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (TiltProp *)create_task_with_arg(
            parent, (TaskCallback)update_tilt_prop,
            (TaskCallback)draw_tilt_prop, (TaskInit)init_tilt_prop,
            (TaskCallback)destroy_tilt_prop, sizeof(TiltProp), id, placement,
            0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

#pragma opt_propagation off
void init_tilt_prop(TiltProp *prop, void *arg)
{
    StageObjectPlacement *placement = arg;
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
    prop->body = create_collision_group(stage_object_collision[i]);
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->sound_id = 1;
    prop->sound = 0;
    prepare_tilt_prop(prop);
}

#pragma opt_propagation reset
void destroy_tilt_prop(TiltProp *prop)
{
    if (prop->body) {
        free_collision_group(prop->body);
    }
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}

/* PERPENDICULAR_TOLERANCE is 30 degrees. the tilt turns TILT_SPEED angle units
 * a thirtieth of a second. it holds once its ticks pass TILT_TIME thirtieths of
 * a second. at 30 ticks a second it turns 25 times, 12500 in all. at 25 it
 * turns 21 times, 12600 */
#define HIT_SPEED 0.75F
#define PERPENDICULAR_TOLERANCE 0x1555
#define TILT_SPEED 500.0F
#define TILT_TIME 23.664F

void update_tilt_prop(TiltProp *prop)
{
    Vec3 axis = stage2_tilt_axis;
    Vec3 direction;

    switch (prop->state) {
    case HIT_MOTION_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER &&
            get_stage_speed() > HIT_SPEED) {
            Vec3 *velocity = get_stage_velocity();
            float cross;
            njPushMatrix(0);
            njUnitMatrix(0);
            rotate_y(prop->rotation.y);
            transform_vector(&axis, &direction);
            njPopMatrix(1);
            cross = velocity->z * direction.x - velocity->x * direction.z;
            if (fabs(cross) > fabs(njCos(PERPENDICULAR_TOLERANCE))) {
                prop->step.x = cross > 0 ? -(TILT_SPEED * MOTION_STEP)
                                         : (TILT_SPEED * MOTION_STEP);
                prop->ticks = 0;
                prop->state = HIT_MOTION_PLAY;
            }
        }
        break;
    case HIT_MOTION_PLAY:
        prop->rotation.x += prop->step.x;
        if (prop->ticks > TILT_TIME / MOTION_STEP) {
            prop->state = HIT_MOTION_HOLD;
        }
        prop->ticks++;
        break;
    case HIT_MOTION_HOLD:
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
    prepare_tilt_prop(prop);
}

void draw_tilt_prop(TiltProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_visible_tree_easy(prop->model, range_a_limit);
    }
}
