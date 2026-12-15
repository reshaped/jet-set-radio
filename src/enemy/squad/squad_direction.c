#include "player/player.h"
#include "motion/vector.h"
#include "enemy/squad/squad_member.h"
#include "stages/group.h"

#define GROUP(task) ((SquadGroup *)(task))
#define PLAYER(task) (GROUP(task)->owner->player)
#define FLAGS(i) WAYPOINT_FIELD(point, i, flags, unsigned short)
#define LENGTH(i) WAYPOINT_FIELD(point, i, distance, float)

void choose_squad_direction(Task *task)
{
    int index, next, closest, prev;
    EnemyWaypoint *point;
    float shortest, distance, forward, backward;

    point = GROUP(task)->data;
    index = 0;
    GROUP(task)->previous_route_step = GROUP(task)->route_step;
    while (point->flags & WAYPOINT_SPECIAL) {
        ++point;
        ++index;
    }
    shortest = njDistanceP2P(&PLAYER(task)->position, &point->position);
    closest = index++;
    ++point;
    for (; (unsigned)index < GROUP(task)->count; ++index, ++point) {
        if (!(point->flags & WAYPOINT_SPECIAL)) {
            distance = njDistanceP2P(&PLAYER(task)->position, &point->position);
            if (distance < shortest) {
                shortest = distance;
                closest = index;
            }
        }
    }

    point = GROUP(task)->data;
    next = prev = GROUP(task)->previous_waypoint;
    if (prev == closest) {
        do {
            if ((unsigned)++next >= GROUP(task)->count) {
                next = 0;
            }
        } while (FLAGS(next) & WAYPOINT_SPECIAL);
        forward = njDistanceP2P(&PLAYER(task)->position,
                                &WAYPOINT_FIELD(point, next, position, Vec3));
        do {
            if (--prev < 0) {
                prev = GROUP(task)->count - 1;
            }
        } while (FLAGS(prev) & WAYPOINT_SPECIAL);
#ifdef NONMATCHING
        backward =
            njDistanceP2P(&PLAYER(task)->position, &point[prev].position);
        /* the port measures prev. a tie sets a zero route_step to 1 */
        if (forward == backward && !GROUP(task)->route_step) {
            GROUP(task)->route_step = 1;
        }
#else
        /* @bug backward measures next again, not prev. the two distances tie,
         * so route_step keeps its value, still 0 if no earlier call set it */
        backward = njDistanceP2P(&PLAYER(task)->position,
                                 &WAYPOINT_FIELD(point, next, position, Vec3));
#endif
        if (forward < backward) {
            GROUP(task)->route_step = 1;
        } else if (backward < forward) {
            GROUP(task)->route_step = -1;
        }
        return;
    }

    forward = backward = 0.0F;
    for (;;) {
        if (next != closest) {
            forward += LENGTH(next);
            do {
                float *distances;
                (void)(distances = &point->distance);
                if ((unsigned)++next >= GROUP(task)->count) {
                    next = 0;
                }
            } while (FLAGS(next) & WAYPOINT_SPECIAL);
        } else if (forward <= backward) {
            GROUP(task)->route_step = 1;
            break;
        }
        if (prev != closest) {
            do {
                if (--prev < 0) {
                    prev = GROUP(task)->count - 1;
                }
            } while (FLAGS(prev) & WAYPOINT_SPECIAL);
            backward += LENGTH(prev);
        } else if (backward <= forward) {
            GROUP(task)->route_step = -1;
            break;
        }
    }
}
