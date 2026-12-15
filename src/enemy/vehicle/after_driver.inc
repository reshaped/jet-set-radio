/* the including source defines ActiveVehicle and names this function
 * AFTER_DRIVER */
#include "collision/segment_call.h"
#include "collision/contact.h"

/* probe with contacts[0] from the enemy to next_position, for the next
 * update's before to read. while the enemy has ENEMY_OBSTACLE, the start
 * moves FRONT_PROBE_RISE along driver->normal. the end then moves one unit
 * against it. otherwise the start rises FRONT_PROBE_RISE and the end drops
 * FRONT_PROBE_DROP. for an enemy at rest on the ground, clear contacts[0]'s
 * hits without probing */
void AFTER_DRIVER(Task *task)
{
    VehicleDriver *driver = (VehicleDriver *)task;
    EnemyTask *enemy = driver->enemy;
    ActiveVehicle *v = (ActiveVehicle *)driver->vehicle;
    Vec3 start, end;

    if (!(enemy->flags & ENEMY_AIRBORNE) && enemy->speed == 0 &&
        enemy->vertical_speed == 0) {
        v->contacts[0].hits = 0;
        return;
    }
    start = enemy->position;
    end = driver->next_position;
    if (driver->enemy->flags & ENEMY_OBSTACLE) {
        start.x += driver->normal.x * FRONT_PROBE_RISE;
        start.y += driver->normal.y * FRONT_PROBE_RISE;
        start.z += driver->normal.z * FRONT_PROBE_RISE;
        end.x -= driver->normal.x;
        end.y -= driver->normal.y;
        end.z -= driver->normal.z;
    } else {
        start.y += FRONT_PROBE_RISE;
        end.y -= FRONT_PROBE_DROP;
    }
    REGISTER_LOCAL_SEGMENT(v->contacts[0].segment, LOCAL_POINT(start, 1),
                           LOCAL_POINT(end, 0), &v->contacts[0].hits, task->id,
                           3);
}
