#ifndef JGR_ENEMY_WAYPOINT_H
#define JGR_ENEMY_WAYPOINT_H

#include "motion/vec3.h"

/* a point of the route a rocket squad, the tank or a helicopter follows.
 * speed is the speed an enemy heading for the point brakes or accelerates
 * to. distance is the length from the point to the next. member_count is
 * read from a route's first point alone, into EnemyTask.count. a count of 0
 * places the enemy already ENEMY_DEPARTED */
typedef struct {
    Vec3 position;
    float speed, distance;
    unsigned short flags;
    unsigned short member_count;
} EnemyWaypoint;

enum {
    WAYPOINT_REVERSE = 1,
    WAYPOINT_LOCK_DIRECTION = 2,
    WAYPOINT_DETAIL = 4,
    WAYPOINT_STOP = 8,
    WAYPOINT_SKIP = 0x10,
    WAYPOINT_AIM = 0x20,
    /* the points a rocket squad's or a helicopter's search steps over. the
     * tank's steps over WAYPOINT_SKIP alone */
    WAYPOINT_SPECIAL = WAYPOINT_STOP | WAYPOINT_SKIP
};

/* CodeWarrior's arm spells the index i as the byte offset (2i + i) * 8.
 * that is i * sizeof(EnemyWaypoint), 24 bytes */
#ifdef __MWERKS__
#define WAYPOINT_OFFSET(i) ((((i) << 1) + (unsigned)(i)) * 4 * 2)
#define WAYPOINT_AT(p, i) ((EnemyWaypoint *)((char *)(p) + WAYPOINT_OFFSET(i)))
#define WAYPOINT_FIELD(p, i, member, type)                                     \
    (*(type *)((char *)&(p)->member + WAYPOINT_OFFSET(i)))
#else
#define WAYPOINT_AT(p, i) (&(p)[i])
#define WAYPOINT_FIELD(p, i, member, type) ((p)[i].member)
#endif

#ifdef NONMATCHING
#include "runtime.h"

/* the ticks a speed takes to fall to target by step a tick. the callers'
 * other arms compute ceil((speed - target) / step) and convert it to
 * unsigned. this gives the same count wherever that conversion is defined,
 * and 0 wherever it isn't */
static inline unsigned braking_ticks(float speed, float target, float step)
{
    double ticks;
    if (step <= 0 || speed <= target) {
        return 0;
    }
    ticks = ceil((speed - target) / step);
    return ticks < 0x1p32F ? (unsigned)ticks : 0;
}

/* the formations a rocket squad, type 8 or 24, or the tank takes by
 * member_count */
#define ROUTE_FORMATIONS 5
/* the most points a helicopter's route holds, since a helicopter keeps route
 * indices in shorts. the helicopters are types 13, 15 and 32 */
#define ROUTE_POINT_LIMIT 32768

/* whether an enemy of type can follow a route of count points. the port
 * tests this before it spawns one. the route needs 2 points or more, and
 * one point the enemy's search doesn't step over. without that point, the
 * searches run past the route or never end. type 10 is ENEMY_TANK */
static inline int valid_enemy_route(unsigned type, const EnemyWaypoint *points,
                                    int count)
{
    unsigned skip = type == 10 ? WAYPOINT_SKIP : WAYPOINT_SPECIAL;
    int i;

    if (!points || count < 2) {
        return 0;
    }
    if (type == 8 || type == 10 || type == 24) {
        if (!points[0].member_count ||
            points[0].member_count > ROUTE_FORMATIONS) {
            return 0;
        }
    } else if (count > ROUTE_POINT_LIMIT) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        if (!(points[i].flags & skip)) {
            return 1;
        }
    }
    return 0;
}
#endif

#endif
