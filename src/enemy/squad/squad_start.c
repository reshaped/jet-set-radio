#pragma opt_common_subs off
#include "enemy/squad/enemy_squads.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

/* a new squad first climbs or descends straight toward its waypoint's height.
 * it sets off along its route once within APPROACH_MARGIN of that height */
#define APPROACH_MARGIN 20.0F

void squad_group_start(Task *task)
{
    Vec3 next, delta;
    unsigned flags;

    GROUP(task)->owner->speed = GROUP(task)->data[0].speed;
    GROUP(task)->owner->position = GROUP(task)->data[0].position;
    GROUP(task)->waypoint = 0;
    GROUP(task)->previous_waypoint = 0;
    choose_squad_waypoint(task);
    flags = GROUP(task)->data[0].flags;
    if (flags & WAYPOINT_LOCK_DIRECTION) {
        GROUP(task)->owner->flags |= FORMATION_SIGNAL;
    }
    if (flags & WAYPOINT_DETAIL) {
        GROUP(task)->owner->flags |= FORMATION_ALLOW_ATTACK;
    }
    /* @bug the assignment clears the FORMATION_SIGNAL and
     * FORMATION_ALLOW_ATTACK just set from the first waypoint's flags. the
     * squad sets off with neither */
    GROUP(task)->owner->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;

    next = GROUP(task)->data[1].position;
    delta.x = next.x - GROUP(task)->owner->position.x;
    delta.y = next.y - GROUP(task)->owner->position.y;
    delta.z = next.z - GROUP(task)->owner->position.z;
    aim_toward_vector(&GROUP(task)->owner->rotation, &delta, ANGLE_HALF_TURN);
    /* squad_group_approach_waypoint reads rotation.x as a direction: 0
     * descends and ANGLE_HALF_TURN climbs */
    if (GROUP(task)->owner->rotation.x < 0) {
        GROUP(task)->owner->rotation.x = ANGLE_HALF_TURN;
    } else {
        GROUP(task)->owner->rotation.x = 0;
    }
    GROUP(task)->state = FORMATION_WAIT;
}

#pragma opt_common_subs on
void squad_group_wait_for_path(Task *task)
{
    if (poll_enemy_trigger(GROUP(task)->owner)) {
        ChainPoint *member = GROUP(task)->owner->chain;
        GROUP(task)->owner->flags &= ~ENEMY_HIDDEN;
        GROUP(task)->owner->flags &= ~ENEMY_WAIT_PATH;
        GROUP(task)->state = FORMATION_APPROACH;
        for (; member; member = member->next) {
            member->flags &= ~ENEMY_WAIT_PATH;
        }
    }
}

void squad_group_approach_waypoint(Task *task)
{
    switch (GROUP(task)->phase) {
    case 0:
        if (!GROUP(task)->owner->rotation.x) {
            GROUP(task)->owner->position.y -= GROUP(task)->owner->speed;
            if (GROUP(task)->owner->position.y <
                SQUAD_WAYPOINT_FLOAT(GROUP(task), position.y) +
                    APPROACH_MARGIN) {
                ++GROUP(task)->phase;
            }
        } else {
            GROUP(task)->owner->position.y += GROUP(task)->owner->speed;
            if (GROUP(task)->owner->position.y >
                SQUAD_WAYPOINT_FLOAT(GROUP(task), position.y) +
                    (-APPROACH_MARGIN)) {
                ++GROUP(task)->phase;
            }
        }
        break;
    case 1:
        if (advance_squad_route(task)) {
            choose_squad_waypoint(task);
            GROUP(task)->state = FORMATION_SELECT_ACTION;
        }
        break;
    }
}

void squad_group_select_action(Task *task)
{
    ChainPoint *member;
    if (GROUP(task)->owner->flags & FORMATION_SIGNAL) {
        GROUP(task)->state = FORMATION_SIGNAL_CHAIN;
    } else if (squad_player_in_range(task)) {
        if (squad_player_moving_forward(task)) {
            if (GROUP(task)->player_ahead) {
                GROUP(task)->state = FORMATION_ADJUST_HEIGHT;
            } else {
                GROUP(task)->state = FORMATION_FOLLOW_TIMED_ROUTE;
            }
        } else {
            if (GROUP(task)->player_ahead) {
                GROUP(task)->state = FORMATION_FOLLOW_FLAGGED_ROUTE;
            } else {
                GROUP(task)->state = FORMATION_TURNAROUND;
            }
        }
    } else {
        for (member = GROUP(task)->owner->chain; member;
             member = member->next) {
            member->flags &= ~ENEMY_ATTACK_REQUEST;
        }
        if (GROUP(task)->owner->flags & FORMATION_MODE_CHANGE) {
            GROUP(task)->state = FORMATION_SIGNAL_MODE;
        } else if (GROUP(task)->route_step ==
                   GROUP(task)->previous_route_step) {
            GROUP(task)->state = FORMATION_FOLLOW_ROUTE;
        } else {
            GROUP(task)->state = FORMATION_TURNAROUND;
        }
    }
    GROUP(task)->phase = 0;
    GROUP(task)->ticks = 0;
}
