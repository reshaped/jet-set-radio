/* a TankGroup's states, which tank_states indexes by group->state.
 * update_tank_group sets phase and ticks to 0 when the state changes */
#include "timing.h"
#include "object/route_guide.h"
#include "player/player.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "motion/vector.h"
#include "enemy/tank/group.h"
#include "stages/group.h"

/* 120 degrees. tank_group_select_route stops the group to turn in place when
 * its yaw is this far or farther from target_yaw */
#define STOP_TO_TURN_ANGLE 0x5555

/* the phases of tank_group_turn */
#define TURN_AIM 0
#define TURN_WAIT_FOR_TANKS 1
#define TURN_DONE 2

/* the phases of tank_group_approach_player */
#define APPROACH_BRAKE 0
#define APPROACH_HOLD 1
#define APPROACH_DONE 2

void tank_group_start(TankGroup *group)
{
    Vec3 next, delta;
    group->owner->speed = group->data[0].speed;
    group->position = group->owner->position = group->data[0].position;
    group->owner->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    group->waypoint = 0;
    group->route_step = 1;
    choose_tank_waypoint(group);

    next = group->data[1].position;
    delta.x = next.x - group->owner->position.x;
    delta.y = next.y - group->owner->position.y;
    delta.z = next.z - group->owner->position.z;
    aim_toward_vector(&group->owner->rotation, &delta, ANGLE_HALF_TURN);
    group->state = TANK_GROUP_WAIT_FOR_PATH;
}

void tank_group_wait_for_path(TankGroup *group)
{
    if (group->owner->flags & ENEMY_HIDDEN) {
        if (enemy_view_distance(&group->owner->position,
                                group->movement->fade_end) < 0.0F) {
            group->owner->flags &= ~ENEMY_HIDDEN;
        } else {
            return;
        }
    }
    if (poll_enemy_trigger(group->owner)) {
        ChainPoint *member = group->owner->chain;
        group->owner->flags &= ~ENEMY_HIDDEN;
        group->owner->flags &= ~ENEMY_WAIT_PATH;
        group->state = TANK_GROUP_FOLLOW_ROUTE;
        for (; member; member = member->next) {
            member->flags &= ~ENEMY_WAIT_PATH;
        }
    }
}

void tank_group_select_route(TankGroup *group)
{
    /* @bug nothing writes target_yaw, so it stays 0 from create_task. a
     * group that takes a new waypoint stops to turn when its yaw is
     * STOP_TO_TURN_ANGLE or more from 0, wherever the waypoint lies */
    if (tank_in_range(group)) {
        group->state = TANK_GROUP_APPROACH_PLAYER;
    } else if (choose_tank_waypoint(group)) {
        group->state = TANK_GROUP_WAIT_FOR_RANGE;
    } else if (fabs((double)signed_angle_difference(group->owner->rotation.y,
                                                    group->target_yaw)) <
               STOP_TO_TURN_ANGLE) {
        group->state = TANK_GROUP_FOLLOW_ROUTE;
    } else {
        group->state = TANK_GROUP_TURN;
    }
    group->phase = 0;
    group->ticks = 0;
}

void tank_group_follow_route(TankGroup *group)
{
    if (advance_tank_route(group)) {
        group->state = TANK_GROUP_SELECT_ROUTE;
    }
}

void tank_group_wait_for_range(TankGroup *group)
{
    if (tank_in_range(group)) {
        group->state = TANK_GROUP_APPROACH_PLAYER;
    } else if (++group->ticks > GAME_TICKS_PER_SECOND) {
        group->state = TANK_GROUP_SELECT_ROUTE;
    }
}

void tank_group_turn(TankGroup *group)
{
    Vec3 delta;
    ChainPoint *member, *cursor;

    switch (group->phase) {
    case TURN_AIM:
        member = group->owner->chain;
        delta = SQUAD_POINT(group, group->waypoint, position, Vec3);
        for (; member; member = member->next) {
            member->flags |= TANK_TURN_REQUEST;
        }
        group->owner->speed = 0.0F;
        njSubVector(&delta, &group->owner->position);
        aim_toward_vector(&group->owner->rotation, &delta, ANGLE_HALF_TURN);
        group->owner->rotation.x = 0;
        ++group->phase;
        /* fall through */
    case TURN_WAIT_FOR_TANKS:
        for (cursor = group->owner->chain; cursor; cursor = cursor->next) {
            if (cursor->flags & TANK_TURN_REQUEST) {
                return;
            }
        }
        ++group->phase;
        break;
    case TURN_DONE:
        group->state = TANK_GROUP_FOLLOW_ROUTE;
        break;
    }
}

void tank_group_approach_player(TankGroup *group)
{
    EnemyTask *owner;
    /* @bug APPROACH_BRAKE advances phase a second time when it finds the
     * group stopped, or when braking would take its speed below 0. such a
     * group skips APPROACH_HOLD, the only phase that requests the attack.
     * while it stays in range, tank_group_select_route sends it back here
     * still stopped. it requests no attack until it leaves range */
    switch (group->phase) {
    case APPROACH_BRAKE:
        if (group->owner->speed > 0.0F) {
            group->owner->speed -= group->movement->deceleration;
            if (group->owner->speed < 0.0F) {
                group->owner->speed = 0.0F;
                ++group->phase;
            }
        } else {
            ++group->phase;
        }
        move_tank_forward(group);
        ++group->phase;
        break;
    case APPROACH_HOLD:
        if (tank_in_range(group)) {
            group->owner->flags |= ENEMY_ATTACK_REQUEST;
        } else {
            group->owner->flags &= ~ENEMY_ATTACK_REQUEST;
            ++group->phase;
        }
        break;
    case APPROACH_DONE:
        group->state = TANK_GROUP_SELECT_ROUTE;
        break;
    }
    owner = group->owner;
    report_enemy_distance(
        owner->type, owner->count,
        njDistanceP2P(&owner->position, &owner->player->position));
}

void tank_group_advance_route(TankGroup *group)
{
    if (advance_tank_route(group)) {
        choose_tank_waypoint(group);
    }
}
