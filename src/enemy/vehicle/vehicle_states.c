#include "player/player.h"
#include "enemy/enemy_vehicle.h"
#include "enemy/enemy_resources.h"
#include "motion/aim.h"
#include "enemy/enemy_variant.h"
#include "sound/playback.h"
#include "stages/group.h"

#pragma opt_common_subs off
void vehicle_clear_aim(Task *task)
{
    if (VEHICLE(task)->sound) {
        delete_task(&VEHICLE(task)->sound->task);
        VEHICLE(task)->sound = 0;
    }
    VEHICLE(task)->point.flags &= ~ENEMY_ATTACK_REQUEST;
    if (VEHICLE(task)->state != VEHICLE_ANIM_FIRE &&
        VEHICLE(task)->state != VEHICLE_ANIM_FINISH) {
        VEHICLE(task)->action = VEHICLE_ACTION_TRACK_YAW;
    }
}

void update_vehicle_aim(Vehicle *v)
{
    EnemyTask *enemy = (EnemyTask *)v->task.parent;
    Angles *rotation = &v->point.rotation;
    Vec3 delta;

    v->yaw_before_aim = v->point.rotation.y;
    if ((v->point.flags & ENEMY_ATTACK_REQUEST) ||
        (enemy->flags & ENEMY_ATTACK_REQUEST)) {
        delta.x = enemy->player->position.x - v->point.position.x;
        delta.y = enemy->player->position.y - v->point.position.y;
        delta.z = enemy->player->position.z - v->point.position.z;
        aim_toward_vector(rotation, &delta, v->group->ranges->angle_limit);
    }
}

void vehicle_motion_ready(Task *task)
{
    if (!VEHICLE(task)->started) {
        if (!VEHICLE(task)->facing) {
            VEHICLE(task)->motion = VEHICLE(task)->motions[VEHICLE_CLIP_READY];
        } else {
            VEHICLE(task)->motion =
                VEHICLE(task)->motions[VEHICLE_CLIP_FRONT_READY];
        }
        VEHICLE(task)->frame = 0;
        ++VEHICLE(task)->started;
    } else if (advance_motion(VEHICLE(task)->motion, &VEHICLE(task)->frame, 1,
                              MOTION_CLAMP)) {
        VEHICLE(task)->point.flags |= VEHICLE_READY_TO_FIRE;
    }
}

void vehicle_motion_fire(Task *task)
{
    int angle;
    if (!VEHICLE(task)->started) {
        if (!VEHICLE(task)->facing) {
            VEHICLE(task)->motion = VEHICLE(task)->motions[VEHICLE_CLIP_FIRE];
        } else {
            VEHICLE(task)->motion =
                VEHICLE(task)->motions[VEHICLE_CLIP_FRONT_FIRE];
        }
        VEHICLE(task)->overlay = enemy_shared_motion_a;
        VEHICLE(task)->frame = 0;
        ++VEHICLE(task)->started;
        VEHICLE(task)->overlay_frame = 0;
        if (!VEHICLE(task)->sound) {
            VEHICLE(task)->sound = play_enemy_sound(
                task, &VEHICLE(task)->point.position, VEHICLE_SFX_FIRE);
        }
        return;
    }
    advance_vehicle_fire(VEHICLE(task));
    angle = signed_angle_difference(VEHICLE(task)->point.rotation.y,
                                    VEHICLE(task)->yaw_before_aim);
    if (!angle) {
        VEHICLE(task)->turn = 0;
        VEHICLE(task)->turn_frame = 0;
    } else if (angle > 0) {
        if (!VEHICLE(task)->facing) {
            VEHICLE(task)->turn =
                VEHICLE(task)->motions[VEHICLE_CLIP_TURN_LEFT];
        } else {
            VEHICLE(task)->turn =
                VEHICLE(task)->motions[VEHICLE_CLIP_FRONT_TURN_LEFT];
        }
        advance_motion(VEHICLE(task)->turn, &VEHICLE(task)->turn_frame, 1,
                       MOTION_LOOP);
    } else {
        if (!VEHICLE(task)->facing) {
            VEHICLE(task)->turn =
                VEHICLE(task)->motions[VEHICLE_CLIP_TURN_RIGHT];
        } else {
            VEHICLE(task)->turn =
                VEHICLE(task)->motions[VEHICLE_CLIP_FRONT_TURN_RIGHT];
        }
        advance_motion(VEHICLE(task)->turn, &VEHICLE(task)->turn_frame, 1,
                       MOTION_LOOP);
    }
}

void vehicle_motion_finish(Task *task)
{
    if (!VEHICLE(task)->started) {
        if (!VEHICLE(task)->facing) {
            VEHICLE(task)->motion = VEHICLE(task)->motions[VEHICLE_CLIP_FINISH];
        } else {
            VEHICLE(task)->motion =
                VEHICLE(task)->motions[VEHICLE_CLIP_FRONT_FINISH];
        }
        VEHICLE(task)->frame = 0;
        ++VEHICLE(task)->started;
    } else if (advance_motion(VEHICLE(task)->motion, &VEHICLE(task)->frame, 1,
                              MOTION_CLAMP)) {
        VEHICLE(task)->state = VEHICLE_ANIM_IDLE;
    }
}
