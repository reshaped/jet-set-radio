#pragma opt_propagation off
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))
#define FLAGS(i) WAYPOINT_FIELD(point, i, flags, unsigned short)

void choose_squad_waypoint(Task *task)
{
    unsigned route_mask;
    int index;
    EnemyWaypoint *point;
    int next;
    unsigned flags;

    route_mask = FORMATION_SIGNAL;
    point = GROUP(task)->data;
    index = GROUP(task)->waypoint;
    GROUP(task)->previous_waypoint = index;
    if ((GROUP(task)->owner->flags & route_mask) ||
        GROUP(task)->state == FORMATION_FOLLOW_TIMED_ROUTE) {
        do {
            index += GROUP(task)->route_step;
            if (index < 0) {
#ifdef NONMATCHING
                index = GROUP(task)->count - 1;
#else
                /* @bug a step back from waypoint 0 lands on count, one past
                 * the last waypoint. unless the flags there hold
                 * WAYPOINT_SPECIAL, the squad heads for that entry. the port
                 * steps to count - 1 */
                index = GROUP(task)->count;
#endif
            } else if (index >= GROUP(task)->count) {
                index = 0;
            }
        } while (FLAGS(index) & WAYPOINT_SPECIAL);
        GROUP(task)->waypoint = index;
        GROUP(task)->owner->flags &= ~FORMATION_MODE_CHANGE;
    } else {
        choose_squad_direction(task);
        do {
            next = index + 1;
            if (next >= GROUP(task)->count) {
                next = 0;
            }
            if (FLAGS(next) & WAYPOINT_STOP) {
                if (GROUP(task)->owner->flags & FORMATION_MODE_CHANGE) {
                    GROUP(task)->owner->flags &= ~FORMATION_MODE_CHANGE;
                } else if (!squad_player_in_range(task)) {
                    GROUP(task)->owner->flags |= FORMATION_MODE_CHANGE;
                    index = next;
                    break;
                }
            } else {
                GROUP(task)->owner->flags &= ~FORMATION_MODE_CHANGE;
            }
            index += GROUP(task)->route_step;
            if (index < 0) {
                index = GROUP(task)->count - 1;
            } else if (index >= GROUP(task)->count) {
                index = 0;
            }
        } while (FLAGS(index) & WAYPOINT_SPECIAL);
        GROUP(task)->waypoint = index;
    }

    flags = FLAGS(GROUP(task)->previous_waypoint);
    if (flags & WAYPOINT_LOCK_DIRECTION) {
        if (flags & WAYPOINT_REVERSE) {
            if (GROUP(task)->route_step > 0) {
                GROUP(task)->owner->flags &= ~FORMATION_SIGNAL;
            } else {
                GROUP(task)->owner->flags |= FORMATION_SIGNAL;
                if (GROUP(task)->owner->flags & FORMATION_MODE_CHANGE) {
                    GROUP(task)->owner->flags &= ~FORMATION_MODE_CHANGE;
                    if (--GROUP(task)->waypoint < 0) {
                        GROUP(task)->waypoint = GROUP(task)->count - 1;
                    }
                }
            }
        } else {
            if (GROUP(task)->route_step > 0) {
                GROUP(task)->owner->flags |= FORMATION_SIGNAL;
                if (GROUP(task)->owner->flags & FORMATION_MODE_CHANGE) {
                    GROUP(task)->owner->flags &= ~FORMATION_MODE_CHANGE;
                    if (++GROUP(task)->waypoint >= GROUP(task)->count) {
                        GROUP(task)->waypoint = 0;
                    }
                }
            } else {
                GROUP(task)->owner->flags &= ~FORMATION_SIGNAL;
            }
        }
    }
    if (flags & WAYPOINT_DETAIL) {
        if (flags & WAYPOINT_REVERSE) {
            if (GROUP(task)->route_step > 0) {
                GROUP(task)->owner->flags &= ~FORMATION_ALLOW_ATTACK;
            } else {
                GROUP(task)->owner->flags |= FORMATION_ALLOW_ATTACK;
            }
        } else {
            if (GROUP(task)->route_step > 0) {
                GROUP(task)->owner->flags |= FORMATION_ALLOW_ATTACK;
            } else {
                GROUP(task)->owner->flags &= ~FORMATION_ALLOW_ATTACK;
            }
        }
    }
    GROUP(task)->owner->target =
        &WAYPOINT_FIELD(point, GROUP(task)->waypoint, position, Vec3);
    calculate_squad_braking(task);
}
