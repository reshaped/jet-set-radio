#pragma opt_common_subs off
#include "player/player.h"
#include "enemy/tank/tank.h"
#include "runtime.h"
#include "enemy/enemy_tracking.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "enemy/tank/group.h"
#include "enemy/tank/effect.h"
#include "enemy/enemy_sound.h"

void tank_start(Tank *tank)
{
    tank->state = TANK_WAIT_FOR_MOTION;
    tank->started = 0;
    tank->overlay_started = 0;
    tank->animation = TANK_ANIM_IDLE;
    tank->overlay = TANK_ANIM_NO_OVERLAY;
    tank->frame = 0;
    tank->layer_frame = 0;
    tank->parity = 0;
    njMemCopy(&tank->point.rotation, &tank->group->owner->rotation,
              sizeof(Angles));
    tank->unused_value = 0;
}

void tank_wait_for_motion(Tank *tank)
{
    if (tank->point.flags & ENEMY_STOP_REQUEST) {
        tank->point.flags |= ENEMY_DEPARTED;
    } else if (!(tank->point.flags & ENEMY_WAIT_PATH)) {
        tank->state = TANK_MOVE;
        tank->animation = TANK_ANIM_START;
        tank->point.flags &= ~ENEMY_HIDDEN;
    }
}

void tank_move(Tank *tank)
{
    move_tank(tank);
    if (tank->point.flags & (TANK_TURN_REQUEST | ENEMY_ATTACK_REQUEST)) {
        tank->state = TANK_BRAKE;
        if (tank->point.speed != 0) {
            tank->animation = TANK_ANIM_BRAKE;
        }
    }
    if (tank->barrel_yaw) {
        tank->barrel_yaw =
            step_angle(tank->barrel_yaw, 0, tank_movement.aim_step);
    }
}

void tank_track_target(Tank *tank)
{
    Angles rotation;
    Vec3 delta;
    int turn;

    enemy_marker_requested = 1;
    delta = tank->group->owner->player->position;
    njSubVector(&delta, &tank->point.position);
    if (game_sqrt(delta.x * delta.x + delta.z * delta.z) <=
        tank_movement.min_shot_range) {
        tank->point.flags &= ~ENEMY_ATTACK_REQUEST;
        return;
    }
    if (!(tank->group->owner->flags & ENEMY_ATTACK_REQUEST)) {
        tank->point.flags &= ~ENEMY_ATTACK_REQUEST;
        tank->state = TANK_MOVE;
        return;
    }
    aim_toward_vector(&rotation, &delta, ANGLE_HALF_TURN);
    turn = signed_angle_difference(tank->point.rotation.y, rotation.y);
    if (fabs((double)turn) > TANK_AIM_LIMIT) {
        if (tank->turn_speed < tank_movement.max_turn_speed) {
            tank->turn_speed += tank_movement.turn_acceleration;
            if (tank_movement.max_turn_speed < tank->turn_speed) {
                tank->turn_speed = tank_movement.max_turn_speed;
            }
        }
        tank->point.rotation.y =
            step_angle(tank->point.rotation.y, rotation.y, tank->turn_speed);
    } else {
        tank->turn_speed = 0;
        tank->barrel_yaw =
            step_angle(tank->barrel_yaw, turn, tank_movement.aim_step);
        if ((tank->point.flags & ENEMY_ATTACK_REQUEST) &&
            tank->barrel_yaw == turn) {
            tank->state = TANK_WAIT_FOR_SHOT_ANIMATION;
            tank->animation = TANK_ANIM_FIRE;
            target_tank(tank);
            create_tank_effect((Task *)tank, &tank->barrel_points[0],
                               &tank->target);
            if (!tank->shot_sound) {
                tank->shot_sound = play_enemy_sound(
                    (Task *)tank, &tank->point.position, TANK_SFX_FIRE);
            }
        }
    }
}

void tank_wait_for_shot_animation(Tank *tank)
{
    if (tank->animation != TANK_ANIM_FIRE) {
        tank->state = TANK_TRACK_TARGET;
        tank->point.flags &= ~ENEMY_ATTACK_REQUEST;
    }
}

void tank_brake(Tank *tank)
{
    if (tank->point.speed > 0) {
        tank->point.speed -= tank_movement.deceleration;
        if (tank->point.speed <= 0) {
            tank->point.speed = 0;
        } else {
            advance_tank(tank, tank->point.rotation.y);
        }
    }
    if (tank->point.speed == 0) {
        tank->turn_speed = 0;
        if (tank->point.flags & ENEMY_ATTACK_REQUEST) {
            tank->state = TANK_TRACK_TARGET;
            tank->animation = TANK_ANIM_IDLE;
        } else {
            tank->state = TANK_TURN;
            tank->animation = TANK_ANIM_TURN_LOOP;
        }
    }
}

#define BRAKE_TICKS 21.0F
#define HALF_BRAKE_TICKS 10.5F

void tank_turn(Tank *tank)
{
    int turn;
    if (tank->turn_speed < tank_movement.max_turn_speed) {
        tank->turn_speed += tank_movement.turn_acceleration;
        if (tank_movement.max_turn_speed < tank->turn_speed) {
            tank->turn_speed = tank_movement.max_turn_speed;
        }
    }
    tank->point.rotation.y =
        step_angle(tank->point.rotation.y, tank->group->owner->rotation.y,
                   tank->turn_speed);
    turn = signed_angle_difference(tank->point.rotation.y,
                                   tank->group->owner->rotation.y);
    if (turn < 0) {
        tank->turn_negative = 1;
    } else {
        tank->turn_negative = 0;
    }
    /* braking from max_turn_speed for BRAKE_TICKS ticks turns the hull about
     * BRAKE_TICKS times the speed after HALF_BRAKE_TICKS. the speed falls by
     * turn_acceleration a tick. a smaller turn starts the end clip */
    if (fabs((double)turn) <
        (tank_movement.max_turn_speed -
         tank_movement.turn_acceleration * HALF_BRAKE_TICKS) *
            BRAKE_TICKS) {
        tank->state = TANK_RETURN_TO_HEADING;
        tank->animation = TANK_ANIM_TURN_END;
    }
}

void tank_return_to_heading(Tank *tank)
{
    if (tank->turn_speed > 0) {
        tank->turn_speed -= tank_movement.turn_acceleration;
        if (tank->turn_speed < 0) {
            tank->turn_speed = 0;
        }
    }
    tank->point.rotation.y =
        step_angle(tank->point.rotation.y, tank->group->owner->rotation.y,
                   tank->turn_speed);
    if (tank->animation != TANK_ANIM_TURN_END) {
        tank->state = TANK_MOVE;
        tank->point.flags &= ~TANK_TURN_REQUEST;
    }
}

void tank_reset(Tank *tank)
{
    tank->state = TANK_MOVE;
    tank->started = 0;
    tank->overlay_started = 0;
    tank->animation = TANK_ANIM_IDLE;
    tank->overlay = TANK_ANIM_NO_OVERLAY;
    tank->frame = 0;
    tank->layer_frame = 0;
    tank->parity = 0;
    tank->point.flags = (ENEMY_HIDDEN | MEMBER_CAN_ATTACK);
}

void tank_resume(Tank *tank)
{
    if (tank->point.flags & ENEMY_ATTACK_REQUEST) {
        tank->state = TANK_TRACK_TARGET;
    }
    if (tank->barrel_yaw) {
        tank->barrel_yaw =
            step_angle(tank->barrel_yaw, 0, tank_movement.aim_step);
    }
}
