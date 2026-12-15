#include "enemy/sedan/sedan.h"

void sedan_noop(Sedan *v)
{
}

void sedan_select_turn(Sedan *v)
{
    if (v->state != CAR_BEGIN_TURN_B && v->state != CAR_BEGIN_TURN_A) {
        v->driver->enemy->flags |= VEHICLE_TURNING;
        if (v->driver->action & DRIVER_TURN_45_A) {
            v->state = CAR_BEGIN_TURN_A;
        } else {
            v->state = CAR_BEGIN_TURN_B;
        }
    }
}

void sedan_steer_turn(Sedan *v)
{
    switch (v->state) {
    case CAR_TURNED_A:
    case CAR_TURNED_B:
        v->driver->enemy->flags &= ~VEHICLE_TURNING;
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        if (v->driver->enemy->speed != 0) {
            v->driver->enemy->speed -= sedan_drive.deceleration;
            if (v->driver->enemy->speed < 0) {
                v->driver->enemy->speed = 0;
                v->driver->steer = 0;
            }
        }
        break;
    case CAR_BEGIN_TURN_A:
    case CAR_BEGIN_TURN_B:
        break;
    default:
        if (v->driver->action & DRIVER_TURN_45_A) {
            v->state = CAR_BEGIN_TURN_A;
        } else {
            v->state = CAR_BEGIN_TURN_B;
        }
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_TURNING;
        v->driver->steer = steer_driver_sedan;
        break;
    }
}

void sedan_leave_turn(Sedan *v)
{
    if (v->state == CAR_BEGIN_TURN_B) {
        v->state = CAR_BLEND_TURN_B;
    } else if (v->state == CAR_BEGIN_TURN_A) {
        v->state = CAR_BLEND_TURN_A;
    }
}

void sedan_phase_brake(Sedan *v)
{
    switch (v->state) {
    case CAR_LIFT:
        if (!(v->driver->enemy->flags & ENEMY_AIRBORNE)) {
            v->state = CAR_BRAKE;
            v->driver->enemy->vertical_speed = 0.2F;
        }
        break;
    case CAR_BRAKE:
        if (v->driver->enemy->speed > 0) {
            v->driver->enemy->speed -= sedan_drive.deceleration * 3;
            if (v->driver->enemy->speed < 0) {
                v->driver->enemy->speed = 0;
            }
        } else {
            v->driver->steer = 0;
        }
        break;
    default:
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_sedan;
        if (v->driver->airborne_ticks > AIRBORNE_LIMIT) {
            v->state = CAR_LIFT;
        }
        break;
    }
}

static inline void slow_vehicle_sedan(Sedan *v)
{
    if (v->driver->enemy->speed != 0) {
        v->driver->enemy->speed -= sedan_drive.deceleration;
        if (v->driver->enemy->speed < 0) {
            v->driver->enemy->speed = 0;
        }
    }
    if (!(v->driver->enemy->flags & ENEMY_AIRBORNE) &&
        v->driver->enemy->speed == 0 && v->driver->enemy->vertical_speed == 0) {
        v->driver->steer = 0;
    }
}

void sedan_enter_impact(Sedan *v)
{
    switch (v->state) {
    case CAR_IMPACT:
    case CAR_DETAIL_A:
    case CAR_DETAIL_B:
    case CAR_TURNED_A:
    case CAR_TURNED_B:
    case CAR_FINISH_TURN_A:
    case CAR_FINISH_TURN_B:
        slow_vehicle_sedan(v);
        break;
    default:
        if (!(v->driver->enemy->flags & VEHICLE_ACTION_STARTED)) {
            v->state = CAR_IMPACT;
        }
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_sedan;
        break;
    }
    if (v->driver->enemy->flags & ENEMY_OBSTACLE) {
        v->driver->enemy->speed = 3;
    }
}

void sedan_enter_selected(Sedan *v)
{
    switch (v->state) {
    case CAR_IMPACT:
    case CAR_DETAIL_A:
    case CAR_DETAIL_B:
    case CAR_TURNED_A:
    case CAR_TURNED_B:
    case CAR_FINISH_TURN_A:
    case CAR_FINISH_TURN_B:
        slow_vehicle_sedan(v);
        break;
    default:
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_sedan;
        v->state = v->selected_state;
        break;
    }
}

void sedan_stop(Sedan *v)
{
    v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE;
    if (v->driver->enemy->speed != 0) {
        v->driver->steer = steer_driver_sedan;
        v->driver->enemy->speed -= sedan_drive.deceleration;
        if (v->driver->enemy->speed < 0) {
            v->driver->enemy->speed = 0;
        }
    } else {
        v->driver->enemy->flags |= VEHICLE_ACTION_COMPLETE;
        v->driver->steer = 0;
    }
}
