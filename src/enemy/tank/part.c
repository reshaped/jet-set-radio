#include "enemy/tank/part.h"

/* set_enemy_fade's depths for the turret: it keeps its full model out to
 * PART_FADE_START, and fades out by PART_FADE_END */
#define PART_FADE_START 500
#define PART_FADE_END 800

TankPart *create_tank_part(Task *parent)
{
    return (TankPart *)create_task(parent, update_tank_part, draw_tank_part,
                                   init_tank_part, destroy_tank_part,
                                   sizeof(TankPart), allocate_effect_id(), 0);
}

void place_tank_part(TankPart *part, Vec3 *position, Angles *rotation)
{
    part->position = *position;
    njMemCopy(&part->rotation, rotation, sizeof(Angles));
}

void init_tank_part(Task *task)
{
    TankPart *part = (TankPart *)task;

    part->state = TANK_PART_START;
    part->step = 0;
    part->flags = ENEMY_HIDDEN;
    part->ticks = 0;
    part->model = tank_part_models[0];
#ifdef NONMATCHING
    part->lod_model = tank_part_lod_model;
#else
    /* @bug this second store overwrites model, and lod_model stays null.
     * draw_tank_part draws the low-detail model up close, and null as it
     * fades */
    part->model = tank_part_lod_model;
#endif
    part->textures = tank_part_texture;
    part->attachment = enemy_shared_model_b;
}

void destroy_tank_part(Task *task)
{
    free_effect_id(task->id);
}

#define TANK_PART(t) ((TankPart *)(t))

void update_tank_part(Task *task)
{
    if (TANK_PART(task)->flags & ENEMY_DEPARTED) {
        return;
    }
    if (TANK_PART(task)->sound) {
        if (TANK_PART(task)->sound->finished) {
            delete_task(&TANK_PART(task)->sound->task);
            TANK_PART(task)->sound = 0;
        } else {
            position_effect(TANK_PART(task)->sound, &TANK_PART(task)->position);
        }
    }
    tank_part_actions[TANK_PART(task)->state](&TANK_PART(task)->task);
    ++TANK_PART(task)->ticks;
    if (!(TANK_PART(task)->flags & ENEMY_HIDDEN)) {
        njPushMatrixEx();
        njTranslateEx(&TANK_PART(task)->position);
        rotate_y(TANK_PART(task)->rotation.y);
        rotate_x(-TANK_PART(task)->rotation.x);
        rotate_z(-TANK_PART(task)->rotation.z);
        rotate_y(TANK_PART(task)->yaw);
        TANK_PART(task)->task.flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(TANK_PART(task)->task.matrix));
        motion_points(TANK_PART(task)->model, TANK_PART(task)->motion,
                      TANK_PART(task)->frame, &tank_part_targets);
        TANK_PART(task)->joint = tank_part_targets->dst[0];
        njPopMatrixEx();
        create_command(&TANK_PART(task)->task, draw_tank_part_command,
                       init_tank_part_command, 0, sizeof(TankPartCommand));
    }
}

void draw_tank_part(Task *task)
{
    int mode, detail;
    Model *model;
    Vec3 *points;

    if (TANK_PART(task)->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    detail = set_enemy_fade(&tank_part_bounds, PART_FADE_START, PART_FADE_END);
    if (!detail) {
        return;
    }
    if (detail == ENEMY_FULL_DETAIL) {
        model = TANK_PART(task)->model;
        mode = MESH_TOON;
    } else {
        model = TANK_PART(task)->lod_model;
        mode = MESH_EASY;
    }
    njSetTexture(TANK_PART(task)->textures);
    if (TANK_PART(task)->attachment_motion) {
        motion_render_points(model, TANK_PART(task)->motion,
                             TANK_PART(task)->frame, mode, &tank_part_targets);
        njSetTexture(enemy_shared_texture);
        points = tank_part_targets->dst;
        draw_directed_motion(TANK_PART(task)->attachment,
                             TANK_PART(task)->attachment_motion, points,
                             TANK_PART(task)->attachment_frame);
    } else {
        draw_motion(model, TANK_PART(task)->motion, TANK_PART(task)->frame,
                    mode);
    }
}

void init_tank_part_command(Task *task, Command *entry)
{
    TankPart *part = (TankPart *)task;
    TankPartCommand *cmd = (TankPartCommand *)entry;
    cmd->motion = part->motion;
    cmd->frame = part->frame;
    if (part->attachment_motion) {
        cmd->attachment_frame = part->attachment_frame;
    } else {
        cmd->attachment_frame = -1;
    }
}

void draw_tank_part_command(Command *entry)
{
    TankPartCommand *cmd = (TankPartCommand *)entry;
    float depth;
    Vec3 *points;
    if (sphere_depth_visible(&tank_part_bounds.center, tank_part_bounds.radius,
                             500, &depth)) {
        njControl3D(0);
        njSetTexture(tank_part_texture);
        if (cmd->attachment_frame >= 0) {
            motion_render_points(tank_part_models[0], cmd->motion, cmd->frame,
                                 MESH_TOON, &tank_part_targets);
            njSetTexture(enemy_shared_texture);
            points = tank_part_targets->dst;
            draw_directed_motion(enemy_shared_model_b, enemy_shared_motion_b,
                                 points, cmd->attachment_frame);
        } else {
            draw_motion(tank_part_models[0], cmd->motion, cmd->frame,
                        MESH_TOON);
        }
    }
}

void tank_part_start(Task *task)
{
    TankPart *part = (TankPart *)task;

    part->flags |= TANK_PART_REQUEST_ENTER;
    part->timer = tank_part_timing.interval;
    part->state = TANK_PART_OPEN;
    part->yaw = 0;
}

void tank_part_open(Task *task)
{
    if (!TANK_PART(task)->step) {
        if (TANK_PART(task)->flags & TANK_PART_REQUEST_ENTER) {
            return;
        }
        TANK_PART(task)->flags &= ~ENEMY_HIDDEN;
        TANK_PART(task)->motion = tank_part_motions[TANK_PART_CLIP_OPEN];
        TANK_PART(task)->frame = 0;
        ++TANK_PART(task)->step;
    }
    if (advance_motion(TANK_PART(task)->motion, &TANK_PART(task)->frame, 1,
                       MOTION_CLAMP)) {
        TANK_PART(task)->state = TANK_PART_AIM;
        TANK_PART(task)->step = 0;
    }
}
