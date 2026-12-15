#include "player/player.h"
#include "motion/vector.h"
#include "enemy/tank/group.h"
#include "stages/group.h"

#define FLAGS(index) WAYPOINT_FIELD(point, index, flags, unsigned short)

int choose_tank_waypoint(TankGroup *group)
{
    EnemyWaypoint *point = group->data;
    int index;
    if (!(group->owner->flags & (ENEMY_WAIT_PATH | ENEMY_STOP_REQUEST)) &&
        choose_tank_direction((Task *)group)) {
        return 1;
    }
    index = group->waypoint;
#ifdef NONMATCHING
    /* this arm, the port's, takes at most count steps. the original loops
     * forever on a route whose every point has WAYPOINT_SKIP */
    if (group->count <= 0) {
        return 0;
    }
    {
        int remaining = group->count;
        do {
            index += group->route_step;
            if (index < 0) {
                index = group->count - 1;
            } else if (index >= group->count) {
                index = 0;
            }
        } while ((FLAGS(index) & WAYPOINT_SKIP) && --remaining > 0);
    }
#else
    do {
        index += group->route_step;
        if (index < 0) {
            index = group->count - 1;
        } else if (index >= group->count) {
            index = 0;
        }
    } while (FLAGS(index) & WAYPOINT_SKIP);
#endif
    group->waypoint = index;
    group->owner->target =
        &WAYPOINT_FIELD(point, group->waypoint, position, Vec3);
    calculate_tank_braking(group);
    return 0;
}

int tank_in_range(TankGroup *group)
{
    return njDistanceP2P(&group->owner->position,
                         &group->owner->player->position) <=
           group->movement->attack_range;
}
