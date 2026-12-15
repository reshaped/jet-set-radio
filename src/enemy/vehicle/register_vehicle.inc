/* the including source defines ActiveVehicle, REAR_OFFSETS and
 * REGISTER_REAR, and names this function REGISTER_VEHICLE */
#include "collision/motion_call.h"
#include "collision/segment_call.h"
#include "enemy/vehicle/rear_point.h"

/* register the body, which sets rear, until VEHICLE_ACTION_COMPLETE is set.
 * after that, register the collision group, and probe with REGISTER_REAR
 * until VEHICLE_REAR_GROUNDED. REGISTER_VEHICLE's own rear probes start
 * REAR_PROBE_RISE above the higher of rear[i] and height[i]. the vehicle's
 * update calls it with the vehicle's matrix pushed */
void REGISTER_VEHICLE(ActiveVehicle *v)
{
    EnemyTask *enemy = v->driver->enemy;
    Vec3 start, end, rear[2], first, second;

    if (enemy->flags & ENEMY_WAIT_PATH) {
        v->rear[0].y = v->rear[1].y = v->height[0] = v->height[1] =
            enemy->position.y;
        return;
    }
    if (enemy->flags & VEHICLE_ACTION_COMPLETE) {
        REGISTER_MOTION(collision_call, v->group, v->baked, 0, &v->group_hits,
                        v->task.id);
        v->hits = 0;
        if (!(enemy->flags & VEHICLE_REAR_GROUNDED)) {
            REGISTER_REAR(v);
            return;
        }
    } else {
#ifdef __MWERKS__
        push_points(v->rear);
        body_call()(v->body, v->baked, 0, &v->hits, v->task.id);
        pop_argument();
#else
        register_body_motion(v->body, v->baked, 0, &v->hits, v->task.id,
                             v->rear);
#endif
    }

    if (enemy->speed == 0 && enemy->vertical_speed == 0 &&
        v->rear_speed[0] == 0 && v->rear_speed[1] == 0) {
        v->contacts[1].hits = 0;
        v->contacts[2].hits = 0;
        return;
    }
    if (v->state == CAR_LIFT) {
        v->contacts[1].hits = 0;
        v->contacts[2].hits = 0;
        return;
    }
    if (v->state >= CAR_BRAKE && v->state <= CAR_TURNED_B) {
        transform_points(REAR_OFFSETS, rear, 2);
        v->height[0] = rear[0].y;
        v->height[1] = rear[1].y;
        return;
    }

    first = v->rear[0];
    end = first;
    start = first;
    if (v->height[0] > v->rear[0].y) {
        end.y = start.y = v->height[0];
    } else {
        end.y = v->height[0];
    }
    start.y += REAR_PROBE_RISE;
    end.y -= REAR_PROBE_DROP;
    REGISTER_LOCAL_SEGMENT(v->contacts[1].segment, LOCAL_POINT(start, 5),
                           LOCAL_POINT(end, 4), &v->contacts[1].hits,
                           v->task.id, 3);

    copy_rear_point(&second, &v->rear[1]);
    end = second;
    start = second;
    if (v->height[1] > v->rear[1].y) {
        end.y = start.y = v->height[1];
    } else {
        end.y = v->height[1];
    }
    start.y += REAR_PROBE_RISE;
    end.y -= REAR_PROBE_DROP;
    REGISTER_LOCAL_SEGMENT(v->contacts[2].segment, LOCAL_POINT(start, 5),
                           LOCAL_POINT(end, 4), &v->contacts[2].hits,
                           v->task.id, 3);
}
