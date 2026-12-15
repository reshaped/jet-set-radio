#include "draw/ninja_state.h"
#include "enemy/enemy_groups.h"
#include "player/player.h"
#include "enemy/enemy_resources.h"
#include "draw/matrix.h"
#include "motion/enemy_view.h"
#include "motion/vector.h"
#include "enemy/patrol_car/patrol_car.h"
#include "stages/draw.h"
#include "stages/group.h"
#include "stages/stage_targets.h"
#include "motion/layers.h"
#include "motion/shadow.h"
#include "enemy/vehicle/vehicle_command.h"
#include "motion/mesh.h"

void init_vehicle_command_patrol_car(PatrolCar *v, VehicleCommand *cmd);
void destroy_vehicle_command_patrol_car(VehicleCommand *cmd);
void draw_vehicle_command_patrol_car(Command *entry);

/* update_patrol_car also records the car's pose in a command, which a replay
 * draws when it shows that tick. it records none while ENEMY_HIDDEN or
 * VEHICLE_ACTION_COMPLETE is set */
#pragma opt_common_subs off
void update_patrol_car(PatrolCar *v)
{
    EnemyTask *enemy = v->driver->enemy;

    if (enemy->flags & ENEMY_DEPARTED) {
        return;
    }
    update_vehicle_ground_patrol_car(v);
    apply_action_patrol_car(v);
    update_vehicle_patrol_car(v);
#if defined(JGR_EU) || defined(JGR_JP)
    if (v->driver->airborne_ticks == 5) {
        if (v->turn_sound) {
            delete_task(&v->turn_sound->task);
        }
        v->turn_sound =
            play_enemy_sound(&v->task, &v->driver->enemy->position, 0xb0003);
    }
#endif
    njPushMatrixEx();
    njTranslateEx(&enemy->position);
    rotate_y(v->rotation.y);
    rotate_x(-v->rotation.x);
    rotate_z(-v->rotation.z);
    v->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(v->task.matrix));
    register_vehicle_patrol_car(v);
    njPopMatrixEx();
    /* the trail follows two joints of patrol_car_models[0]. while the car is
     * culled, or once update_vehicle_detail_patrol_car swaps that model,
     * v->points stay where they were */
    if (!(enemy->flags & VEHICLE_CULLED) && v->model == patrol_car_models[0]) {
        motion_points(v->model, v->baked, 0, &patrol_car_joint_targets);
        v->points[0] = patrol_car_joint_targets->dst[0];
        v->points[1] = patrol_car_joint_targets->dst[1];
    }
    if (!(enemy->flags & (ENEMY_HIDDEN | VEHICLE_ACTION_COMPLETE))) {
        if (njDistanceP2P(&enemy->position, &enemy->player->position) <
            RECORD_RANGE) {
            create_command(&v->task, draw_vehicle_command_patrol_car,
                           (CommandInit)init_vehicle_command_patrol_car,
                           (CommandCallback)destroy_vehicle_command_patrol_car,
                           sizeof(VehicleCommand));
        }
        add_target_contact(&enemy->position);
    }
}

#pragma opt_common_subs reset
void draw_patrol_car(PatrolCar *v)
{
    int mode, fade;
    EnemyTask *enemy = v->driver->enemy;
    Model *model;

    if (enemy->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    fade = set_enemy_fade(&patrol_car_bounds, patrol_car_drive.near_range,
                          patrol_car_drive.far_range);
    if (fade == ENEMY_CULLED) {
        enemy->flags |= VEHICLE_CULLED;
        if (enemy->flags & ENEMY_STOP_REQUEST) {
            enemy->flags |= ENEMY_DEPARTED;
        }
        return;
    }
    enemy->flags &= ~VEHICLE_CULLED;
    if (fade == ENEMY_FULL_DETAIL) {
        model = v->model;
        mode = MESH_TOON;
        set_mesh_rotation(0);
        draw_motion(v->shadow, v->baked, 0, MESH_ROTATED);
    } else {
        model = v->secondary;
        mode = MESH_EASY;
    }
    njSetTexture(v->textures);
    draw_motion(model, v->baked, 0, mode);
    update_motion_trail(v->trail, v->points, 0);
    if (v->part_motion) {
        njSetTexture(v->part_textures);
        draw_motion(v->part, v->part_motion, v->part_frame, MESH_EASY);
    }
    if (v->detail) {
        /* undo the car's lean, so the detail stays level */
        njPushMatrixEx();
        rotate_z(v->rotation.z);
        rotate_x(v->rotation.x);
        njTranslateEx(&v->detail_position);
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_SHADOW);
        draw_motion(v->detail_model, v->detail, v->detail_frame, MESH_EASY);
        njPopMatrixEx();
    }
}

void init_vehicle_command_patrol_car(PatrolCar *v, VehicleCommand *cmd)
{
    cmd->textures = v->textures;
    cmd->model = v->model;
    cmd->motion = v->motion;
    cmd->layer = v->layer;
    cmd->frame = v->frame;
    cmd->layer_frame = v->layer_frame;
    cmd->part = v->part;
    cmd->part_motion = v->part_motion;
    cmd->part_frame = v->part_frame;
    if (v->detail) {
        capture_vehicle_detail(cmd, &v->detail_frame, &v->rotation,
                               &v->detail_position);
    } else {
        cmd->detail = 0;
    }
    cmd->type = v->driver->enemy->type;
    retain_enemy_bank(cmd->type);
}

void destroy_vehicle_command_patrol_car(VehicleCommand *cmd)
{
    if (cmd->detail) {
        free_block(cmd->detail);
    }
    release_enemy_bank(cmd->type);
}

void draw_vehicle_command_patrol_car(Command *entry)
{
    VehicleCommand *cmd = (VehicleCommand *)entry;
    float depth;

    if (sphere_depth_visible(&patrol_car_bounds.center,
                             patrol_car_bounds.radius, 500, &depth)) {
        njControl3D(0);
        njSetTexture(cmd->textures);
        if (cmd->layer) {
            draw_layered_motion(cmd->model, cmd->motion, cmd->frame, cmd->layer,
                                cmd->layer_frame, MESH_TOON);
        } else {
            draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
        }
        if (cmd->part_motion) {
            njSetTexture(patrol_car_part_texture);
            draw_motion(cmd->part, cmd->part_motion, cmd->part_frame,
                        MESH_EASY);
        }
        if (cmd->detail) {
            njPushMatrixEx();
            rotate_z(cmd->detail->z);
            rotate_x(cmd->detail->x);
            njTranslateEx(&cmd->detail->position);
            njControl3D(NJD_CONTROL_3D_SHADOW);
            draw_motion(patrol_car_detail_model, patrol_car_detail_motion,
                        cmd->detail->frame, MESH_EASY);
            njPopMatrixEx();
        }
    }
}
