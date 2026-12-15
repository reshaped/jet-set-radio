#include "enemy/police_bike/police_bike.h"

void update_airborne_pose_police_bike(PoliceBike *);

void apply_action_police_bike(PoliceBike *v)
{
    if (v->driver->enemy->flags & ENEMY_OBSTACLE) {
        v->driver->action = BIKE_ENTER_IMPACT_B;
    }
#ifdef NONMATCHING
    if (v->driver->action >= POLICE_BIKE_ACTION_COUNT) {
        return;
    }
#endif
    police_bike_actions[v->driver->action](v);
    update_airborne_pose_police_bike(v);
}

void update_airborne_pose_police_bike(PoliceBike *v)
{
    switch (v->state) {
    case BIKE_POSE_HOLD:
        if (!(v->driver->enemy->flags & ENEMY_AIRBORNE)) {
            v->state = BIKE_POSE_FINISH;
        }
        break;
    case BIKE_IDLE:
        if (v->driver->airborne_ticks > AIRBORNE_LIMIT) {
            v->state = BIKE_POSE_HOLD;
        }
        break;
    case BIKE_POSE_FINISH:
        break;
    }
}

void police_bike_noop(PoliceBike *v)
{
}

static inline unsigned select_vehicle_turn(PoliceBike *v)
{
    if (v->state == BIKE_BEGIN_TURN_A) {
        return v->state;
    }
    v->driver->enemy->flags |= VEHICLE_TURNING;
    if (v->driver->action & DRIVER_TURN_45_A) {
        v->state = BIKE_BEGIN_TURN_A;
    } else {
        v->state = BIKE_BEGIN_TURN_B;
    }
    return v->state;
}

void police_bike_select_turn(PoliceBike *v)
{
    if (v->state != BIKE_BEGIN_TURN_B) {
        select_vehicle_turn(v);
    }
}
