#include "player/player.h"
#include "motion/vector.h"
#include "enemy/tank/group.h"
#include "stages/group.h"

#define GROUP(task) ((TankGroup *)(task))
#define FLAGS(i) WAYPOINT_FIELD(point, i, flags, unsigned short)
#define LENGTH(i) WAYPOINT_FIELD(point, i, distance, float)

int choose_tank_direction(Task *task)
{
    int index, next, closest, prev;
    EnemyWaypoint *point;
    float shortest, distance, forward, backward;

    point = GROUP(task)->data;
    index = 0;
    while (point->flags & WAYPOINT_SKIP) {
        ++point;
        ++index;
    }
    shortest =
        njDistanceP2P(&GROUP(task)->owner->player->position, &point->position);
    closest = index++;
    ++point;
    for (; index < GROUP(task)->count; ++index, ++point) {
        if (!(point->flags & WAYPOINT_SKIP)) {
            distance = njDistanceP2P(&GROUP(task)->owner->player->position,
                                     &point->position);
            if (distance < shortest) {
                shortest = distance;
                closest = index;
            }
        }
    }

    point = GROUP(task)->data;
    next = prev = GROUP(task)->waypoint;
    if (prev == closest) {
        do {
            if (++next >= GROUP(task)->count) {
                next = 0;
            }
        } while (FLAGS(next) & WAYPOINT_SKIP);
        forward = njDistanceP2P(&GROUP(task)->owner->player->position,
                                &WAYPOINT_FIELD(point, next, position, Vec3));
        do {
            if (--prev < 0) {
                prev = GROUP(task)->count - 1;
            }
        } while (FLAGS(prev) & WAYPOINT_SKIP);
#ifdef NONMATCHING
        backward = njDistanceP2P(&GROUP(task)->owner->player->position,
                                 &point[prev].position);
        /* the port measures prev. a tie sets a zero route_step to 1 */
        if (forward == backward && !GROUP(task)->route_step) {
            GROUP(task)->route_step = 1;
        }
#else
        /* @bug backward measures next again, not prev. the two distances tie,
         * so route_step keeps its value */
        backward = njDistanceP2P(&GROUP(task)->owner->player->position,
                                 &WAYPOINT_FIELD(point, next, position, Vec3));
#endif
        if (forward < backward) {
            GROUP(task)->route_step = 1;
        } else if (backward < forward) {
            GROUP(task)->route_step = -1;
        }
        return 1;
    }

    forward = backward = 0.0F;
    for (;;) {
        if (next != closest) {
            forward += LENGTH(next);
            if (++next >= GROUP(task)->count) {
                next = 0;
            }
        } else if (forward <= backward) {
            GROUP(task)->route_step = 1;
            break;
        }
        if (prev != closest) {
            if (--prev < 0) {
                prev = GROUP(task)->count - 1;
            }
            backward += LENGTH(prev);
        } else if (backward <= forward) {
            GROUP(task)->route_step = -1;
            break;
        }
    }
    return 0;
}
