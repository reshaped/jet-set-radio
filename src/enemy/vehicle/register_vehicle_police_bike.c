#include "collision/segment_call.h"
#include "enemy/police_bike/police_bike.h"
#include "collision/motion_call.h"

/* probe the bike's one rear point with contacts[1]. during an impact the
 * point is police_bike_rear_offset under the bike's matrix, and otherwise the
 * enemy's position. update_police_bike calls this with that matrix pushed */
void register_vehicle_police_bike(PoliceBike *v)
{
    EnemyTask *enemy = v->driver->enemy;
    Vec3 start, end, point;

    if (enemy->flags & ENEMY_WAIT_PATH) {
        v->rear.y = v->height = enemy->position.y;
        return;
    }
    if (enemy->flags & VEHICLE_ACTION_COMPLETE) {
        REGISTER_MOTION(collision_call, v->group, v->motion, v->frame,
                        &v->group_hits, v->task.id);
        v->hits = 0;
    } else {
        REGISTER_MOTION(body_call, v->body, v->motion, v->frame, &v->hits,
                        v->task.id);
    }
    if (enemy->speed == 0 && enemy->vertical_speed == 0) {
        v->contacts[1].hits = 0;
        return;
    }
    if (v->state >= BIKE_IMPACT_A && v->state <= BIKE_TURN_IMPACT_B) {
        transform_point(&police_bike_rear_offset, &v->rear);
    } else {
        v->rear = enemy->position;
    }
    point = v->rear;
    end = point;
    start = point;
    if (v->height > v->rear.y) {
        end.y = start.y = v->height;
    } else {
        end.y = v->height;
    }
    start.y += REAR_PROBE_RISE;
    end.y -= REAR_PROBE_DROP;
    REGISTER_LOCAL_SEGMENT(v->contacts[1].segment, LOCAL_POINT(start, 2),
                           LOCAL_POINT(end, 1), &v->contacts[1].hits,
                           v->task.id, 3);
}
