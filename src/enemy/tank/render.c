#include "stages/stage_targets.h"
#pragma opt_common_subs off
#include "player/player.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "enemy/tank/group.h"
#include "draw/material.h"
#include "motion/allocate.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

/* a tank's draw, kept in the command histories. destroy_tank_command frees
 * its copy of the pose and releases its hold on the tank's bank. a frame of
 * -1 marks a detail motion that wasn't playing */
typedef struct {
    Command command;
    PoseHeader *pose;
    short first_frame, second_frame;
    float fade;
    Vec3 position;
    Angles rotation;
    unsigned type;
} TankCommand;

/* a tank queues its TankCommand only while the skater is within this
 * distance of it */
#define TANK_QUEUE_RANGE 500

void init_tank_command(Task *task, Command *entry);
void destroy_tank_command(Command *entry);
void draw_tank_command(Command *entry);

static inline void push_tank_matrix(Tank *tank)
{
    njPushMatrixEx();
    njTranslateEx(&tank->point.position);
    rotate_y(tank->point.rotation.y);
    rotate_x(-tank->point.rotation.x);
    rotate_z(-tank->point.rotation.z);
    tank->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(tank->task.matrix));
}

static inline void read_tank_joint(Tank *tank)
{
    if ((tank->point.flags & TANK_TRACK_JOINT) ||
        tank->state == TANK_WAIT_FOR_SHOT_ANIMATION) {
        motion_points(tank->model, tank->pose, 0, &tank_part_mount);
    }
}

static inline void check_tank_part(Tank *tank)
{
    if (!tank->part) {
        spawn_tank_part(tank);
    } else if (tank->part->flags & TANK_PART_FINISHED) {
        delete_task(&tank->part->task);
        tank->part = 0;
    } else {
        sync_tank_part(tank);
    }
}

static inline void queue_tank(Tank *tank)
{
    create_command(&tank->task, draw_tank_command, init_tank_command,
                   destroy_tank_command, sizeof(TankCommand));
}

void update_tank(Tank *tank)
{
    if (tank->point.flags & ENEMY_DEPARTED) {
        return;
    }
    if (tank->sound) {
        if (tank->sound->finished) {
            delete_task(&tank->sound->task);
            tank->sound = 0;
        } else {
            position_effect(tank->sound, &tank->point.position);
        }
    }
    if (tank->shot_sound) {
        if (tank->shot_sound->finished) {
            delete_task(&tank->shot_sound->task);
            tank->shot_sound = 0;
        } else {
            position_effect(tank->shot_sound, &tank->point.position);
        }
    }
    tank->point.distance = njDistanceP2P(&tank->point.position,
                                         &tank->group->owner->player->position);
    read_tank_contacts(tank);
    tank_actions[tank->state](tank);
    animate_tank(tank);
    if (!(tank->point.flags & ENEMY_HIDDEN)) {
        push_tank_matrix(tank);
        check_tank_contacts(tank);
        read_tank_joint(tank);
        njPopMatrixEx();
        check_tank_part(tank);
        if (tank->point.distance < TANK_QUEUE_RANGE) {
            queue_tank(tank);
        }
        add_target_contact(&tank->point.position);
        tank->previous_player_position = tank->player_position;
        tank->player_position = tank->group->owner->player->position;
    }
}

static inline void set_detail_fade(NinjaMaterial *color, float *fade)
{
    if (*fade != 0.0F) {
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(~0U, NJD_FST_UA);
        color->alpha = *fade;
        set_constant_material(color);
    } else {
        njControl3D(NJD_CONTROL_3D_SHADOW);
    }
}

static inline void draw_tank_details(Tank *tank, NinjaMaterial *material)
{
    if (tank->second) {
        NinjaMaterial color = *material;
        njPopMatrixEx();
        njPushMatrixEx();
        njTranslateEx(&tank->barrel_points[0]);
        rotate_y(tank->barrel_rotation.y);
        rotate_x(-tank->barrel_rotation.x);
        rotate_z(-tank->barrel_rotation.z);
        if (tank->first) {
            njSetTexture(tank->first_textures);
            draw_motion(tank->first_model, tank->first, tank->first_frame,
                        MESH_EASY);
        }
        set_detail_fade(&color, &tank->fade);
        njSetTexture(tank->second_textures);
        draw_motion(tank->second_model, tank->second, tank->second_frame,
                    MESH_TOON);
        njPopMatrixEx();
        njPushMatrixEx();
    }
}

static inline int show_target(EnemyTask *owner)
{
    return draw_target_effect(owner->group_target, &owner->target_frame);
}

void draw_tank(Tank *tank)
{
    int detail, mode;
    Model *model;
    if (tank->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    detail = set_enemy_fade(&tank_bounds, tank_movement.fade_start,
                            tank_movement.fade_end);
    if (!detail) {
        tank->point.flags |= TANK_CULLED;
        return;
    }
    tank->point.flags &= ~TANK_CULLED;
    if (detail == ENEMY_FULL_DETAIL) {
        model = tank->model;
        mode = MESH_TOON;
        njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
        draw_motion(tank->shadow, tank->pose, 0, MESH_SHADOW);
    } else {
        model = tank->lod_model;
        mode = MESH_EASY;
    }
    if (!tank->point.index && show_target(tank->group->owner)) {
        njSetTexture(tank->group->owner->target_textures);
        draw_motion(tank->group->owner->group_target->model, tank->pose, 0,
                    MESH_SIMPLE);
    }
    njSetTexture(tank->textures);
    draw_motion(model, tank->pose, 0, mode);
    draw_tank_details(tank, &tank_material);
}

void update_tank_stationary(Tank *tank)
{
    if (tank->point.flags & ENEMY_DEPARTED) {
        return;
    }
    tank_stationary_actions[tank->state](tank);
    animate_tank(tank);
    push_tank_matrix(tank);
    if (!(tank->point.flags & ENEMY_HIDDEN)) {
        register_tank_stationary_collision(tank);
        read_tank_joint(tank);
        check_tank_part(tank);
        if (njDistanceP2P(&tank->point.position,
                          &tank->group->owner->player->position) <
            TANK_QUEUE_RANGE) {
            queue_tank(tank);
        }
    }
    njPopMatrixEx();
    tank->previous_player_position = tank->player_position;
    tank->player_position = tank->group->owner->player->position;
}

void draw_tank_stationary(Tank *tank)
{
    int detail, mode;
    Model *model;
    detail = set_enemy_fade(&tank_bounds, tank_movement.fade_start,
                            tank_movement.fade_end);
    if (!detail) {
#ifdef NONMATCHING
        if (port_is_midpoint()) {
            return;
        }
#endif
        tank->point.flags |= (TANK_CULLED | MEMBER_CAN_ATTACK);
        tank->point.flags &= ~ENEMY_HIDDEN;
        return;
    }
    if (tank->point.flags & ENEMY_HIDDEN) {
        return;
    }
    tank->point.flags &= ~TANK_CULLED;
    if (detail == ENEMY_FULL_DETAIL) {
        model = tank->model;
        mode = MESH_TOON;
        njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
        draw_motion(tank->shadow, tank->pose, 0, MESH_SHADOW);
    } else {
        model = tank->lod_model;
        mode = MESH_EASY;
    }
    njSetTexture(tank->textures);
    draw_motion(model, tank->pose, 0, mode);
    draw_tank_details(tank, &tank_stationary_material);
}

static inline void capture_tank_pose(Tank *tank, TankCommand *cmd)
{
    cmd->pose = copy_motion_pose(tank->model, tank->pose);
#ifdef NONMATCHING
    if (!cmd->pose) {
        cancel_command(&cmd->command);
        return;
    }
#endif
    if (tank->first) {
        cmd->first_frame = tank->first_frame;
    } else {
        cmd->first_frame = -1;
    }
    if (tank->second) {
        cmd->second_frame = tank->second_frame;
        cmd->fade = tank->fade;
        cmd->position = tank->barrel_points[0];
        njMemCopy(&cmd->rotation, &tank->barrel_rotation, sizeof(Angles));
    } else {
        cmd->second_frame = -1;
    }
    cmd->type = tank->group->owner->type;
    retain_enemy_bank(cmd->type);
}

void init_tank_command(Task *task, Command *entry)
{
    capture_tank_pose((Tank *)task, (TankCommand *)entry);
}

void destroy_tank_command(Command *entry)
{
    TankCommand *cmd = (TankCommand *)entry;
    syFree(cmd->pose);
    release_enemy_bank(cmd->type);
}

void draw_tank_command(Command *entry)
{
    TankCommand *cmd = (TankCommand *)entry;
    float depth;
    if (!sphere_depth_visible(&tank_bounds.center, tank_bounds.radius, 500,
                              &depth)) {
        return;
    }
    njControl3D(0);
    njSetTexture(tank_texture);
    draw_pose(tank_models[0], cmd->pose, MESH_TOON);
    if (cmd->second_frame >= 0.0F) {
        NinjaMaterial color = tank_detail_material;
        njPopMatrixEx();
        njPushMatrixEx();
        njTranslateEx(&cmd->position);
        rotate_y(cmd->rotation.y);
        rotate_x(-cmd->rotation.x);
        rotate_z(-cmd->rotation.z);
        if (cmd->first_frame >= 0.0F) {
            njSetTexture(tank_detail_textures[0]);
            draw_motion(tank_first_model, tank_first_motion, cmd->first_frame,
                        MESH_EASY);
        }
        set_detail_fade(&color, &cmd->fade);
        njSetTexture(tank_second_texture);
        draw_motion(tank_second_model, tank_second_motion, cmd->second_frame,
                    MESH_TOON);
        njPopMatrixEx();
        njPushMatrixEx();
    }
}
