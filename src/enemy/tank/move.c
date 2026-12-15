#pragma opt_common_subs off
#include "player/player.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "enemy/tank/group.h"

void spawn_tank_part(Tank *tank)
{
    if (!(tank->point.flags & ENEMY_WAIT_PATH) &&
        njDistanceP2P(&tank->point.position,
                      &tank->group->owner->player->position) <
            tank_movement.part_spawn_radius) {
        tank->point.flags |= TANK_TRACK_JOINT;
        tank->part = create_tank_part(&tank->task);
    }
}

#pragma opt_propagation off
void sync_tank_part(Tank *tank)
{
    unsigned flags;
    place_tank_part(tank->part, tank_part_mount->dst, &tank->point.rotation);
    flags = tank->part->flags;
    if (flags & TANK_PART_REQUEST_ENTER) {
        tank->overlay = TANK_ANIM_OVERLAY_ENTER;
        tank->part->flags &= ~TANK_PART_REQUEST_ENTER;
        tank->overlay_started = 0;
    } else if (flags & TANK_PART_REQUEST_EXIT) {
        tank->overlay = TANK_ANIM_OVERLAY_EXIT;
        tank->part->flags &= ~TANK_PART_REQUEST_EXIT;
        tank->overlay_started = 0;
    }
}

#pragma opt_propagation reset
void move_tank(Tank *tank)
{
    Vec3 delta = tank->point.goal;
    Angles rotation;
    float distance;
    int target, difference;

    adjust_tank_speed(tank);
    tank->point.flags &= ~MEMBER_CAN_ATTACK;
    njSubVector(&delta, &tank->point.position);
    delta.y = 0;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    if (distance == 0) {
        tank->point.flags |= MEMBER_CAN_ATTACK;
        if (tank->point.speed > 0) {
            tank->point.speed -= tank_movement.deceleration;
            if (tank->point.speed < 0) {
                tank->point.speed = 0;
            }
        }
        return;
    }
    njMemCopy(&rotation, &tank->point.rotation, sizeof(Angles));
    target = game_angle(delta.x, delta.z);
    difference = signed_angle_difference(tank->point.rotation.y, target) < 0
                     ? -signed_angle_difference(tank->point.rotation.y, target)
                     : signed_angle_difference(tank->point.rotation.y, target);
    if (tank->steering_step > difference) {
        tank->steering_step = difference;
    } else {
        tank->steering_step = step_angle(tank->steering_step, difference,
                                         tank_movement.steering_acceleration);
        if (tank_movement.max_steering_step < tank->steering_step) {
            tank->steering_step = tank_movement.max_steering_step;
        }
    }
    rotation.y =
        step_angle(tank->point.rotation.y, target, tank->steering_step);
    angles_to_vector(&rotation, &tank->point.velocity);
    if (distance < tank_movement.arrival_radius) {
        tank->point.flags |= MEMBER_CAN_ATTACK;
        tank->point.speed -= tank_movement.deceleration;
        if (tank->point.speed < 0) {
            tank->point.speed = 0;
        }
    } else if (tank->point.speed > distance) {
        tank->point.speed = distance + -1.0F;
        if (tank->point.speed < 0) {
            tank->point.speed = 0;
        }
    }
    advance_tank(tank, rotation.y);
}

void advance_tank(Tank *tank, int angle)
{
    tank->center.x += tank->point.velocity.x * tank->point.speed;
    tank->center.z += tank->point.velocity.z * tank->point.speed;
    njPushMatrixEx();
    njTranslateEx(&tank->center);
    rotate_y(angle);
    rotate_x(-tank->point.rotation.x);
    rotate_z(-tank->point.rotation.z);
    transform_points(tank_corners, tank->corners, 4);
    njPopMatrixEx();
}

#pragma opt_common_subs reset
void adjust_tank_speed(Tank *tank)
{
    TankMovement *movement = tank->group->movement;
    float speed = tank->group->owner->speed + movement->catch_up_speed;

    if (tank->point.speed < speed) {
        tank->point.speed += movement->acceleration;
        if (tank->point.speed > speed) {
            tank->point.speed = speed;
        }
    } else if (tank->point.speed > speed) {
        tank->point.speed -= movement->deceleration;
        if (tank->point.speed < speed) {
            tank->point.speed = speed;
        }
    }
}
