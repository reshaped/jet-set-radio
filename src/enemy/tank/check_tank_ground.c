#include "enemy/ground_probe.h"
#include "enemy/tank/group.h"

/* the ground segment runs from PROBE_RISE above the owner's position to
 * PROBE_DROP below the group's position */
#define PROBE_RISE 5.0F
#define PROBE_DROP 2.0F

void check_tank_ground(Task *task)
{
    TankGroup *group = (TankGroup *)task;
    EnemyTask *owner = group->owner;
    Vec3 start, end;

    if (owner->flags & ENEMY_WAIT_PATH) {
        return;
    }
    if (owner->speed == 0 && owner->vertical_speed == 0) {
        group->hits = 0;
        return;
    }
    start = owner->position;
    end = group->position;
    start.y += PROBE_RISE;
    end.y -= PROBE_DROP;
    PROBE_GROUND(group, start, end, 3);
}
