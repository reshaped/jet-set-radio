#include "enemy/police_bike/police_bike.h"

void police_bike_steer_turn(PoliceBike *v)
{
    switch (v->state) {
    case BIKE_TURN_IMPACT_A:
    case BIKE_TURN_IMPACT_B:
        v->driver->enemy->flags &= ~VEHICLE_TURNING;
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        if (v->driver->enemy->speed > 0) {
            v->driver->enemy->speed -= police_bike_drive.deceleration;
            if (v->driver->enemy->speed < 0) {
                v->driver->enemy->speed = 0;
                v->driver->steer = 0;
            }
        }
        break;
    case BIKE_BEGIN_TURN_A:
    case BIKE_BEGIN_TURN_B:
        break;
    default:
        if (v->driver->action & DRIVER_TURN_45_A) {
            v->state = BIKE_BEGIN_TURN_A;
        } else {
            v->state = BIKE_BEGIN_TURN_B;
        }
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_TURNING;
        v->driver->steer = steer_driver_police_bike;
        break;
    }
}

void police_bike_leave_turn(PoliceBike *v)
{
    if (v->state == BIKE_BEGIN_TURN_B) {
        v->driver->enemy->flags &= ~VEHICLE_TURNING;
        v->state = BIKE_BLEND_TURN_B;
    } else if (v->state == BIKE_BEGIN_TURN_A) {
        v->driver->enemy->flags &= ~VEHICLE_TURNING;
        v->state = BIKE_BLEND_TURN_A;
    }
}

void police_bike_enter_impact_a(PoliceBike *v)
{
    switch (v->state) {
    case BIKE_IMPACT_A:
        slow_vehicle_police_bike(v);
        break;
    default:
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_police_bike;
        v->state = BIKE_IMPACT_A;
        break;
    }
}

void police_bike_enter_impact_b(PoliceBike *v)
{
    switch (v->state) {
    case BIKE_IMPACT_B:
        slow_vehicle_police_bike(v);
        break;
    default:
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_police_bike;
        v->driver->enemy->speed = 3;
        v->state = BIKE_IMPACT_B;
        break;
    }
}

static inline unsigned start_vehicle_pose(PoliceBike *v)
{
    if (v->state == BIKE_POSE_LOOP) {
        return v->state;
    }
    v->state = BIKE_POSE_START;
    return v->state;
}

void police_bike_start_pose(PoliceBike *v)
{
    if (v->state != BIKE_POSE_START) {
        start_vehicle_pose(v);
    }
}
