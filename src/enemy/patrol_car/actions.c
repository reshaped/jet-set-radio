#include "runtime.h"
#include "enemy/patrol_car/patrol_car.h"

void patrol_car_noop(PatrolCar *v)
{
}

void patrol_car_select_turn(PatrolCar *v)
{
    if (v->state != CAR_BEGIN_TURN_B && v->state != CAR_BEGIN_TURN_A) {
        if (v->driver->action & DRIVER_TURN_45_A) {
            v->state = CAR_BEGIN_TURN_A;
        } else {
            v->state = CAR_BEGIN_TURN_B;
        }
        v->driver->enemy->flags |= VEHICLE_TURNING;
    }
}

void patrol_car_steer_turn(PatrolCar *v)
{
    switch (v->state) {
    case CAR_TURNED_A:
    case CAR_TURNED_B:
        v->driver->enemy->flags &= ~VEHICLE_TURNING;
        v->driver->enemy->flags |= VEHICLE_ACTION_STARTED;
        if (v->driver->enemy->speed != 0) {
            v->driver->enemy->speed -= patrol_car_drive.deceleration;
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
        v->driver->steer = steer_driver_patrol_car;
        break;
    }
}

void patrol_car_leave_turn(PatrolCar *v)
{
    if (v->state == CAR_BEGIN_TURN_B) {
        v->driver->enemy->flags &= ~VEHICLE_TURNING;
        v->state = CAR_BLEND_TURN_B;
    } else if (v->state == CAR_BEGIN_TURN_A) {
        v->driver->enemy->flags &= ~VEHICLE_TURNING;
        v->state = CAR_BLEND_TURN_A;
    }
}

void patrol_car_phase_brake(PatrolCar *v)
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
            v->driver->enemy->speed -= patrol_car_drive.deceleration * 3;
            if (v->driver->enemy->speed < 0) {
                v->driver->enemy->speed = 0;
            }
        } else {
            v->driver->steer = 0;
        }
        break;
    default:
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_patrol_car;
        if (v->driver->airborne_ticks > AIRBORNE_LIMIT) {
            v->state = CAR_LIFT;
        }
        break;
    }
}

static inline void slow_vehicle_patrol_car(PatrolCar *v)
{
    if (v->driver->enemy->speed != 0) {
        v->driver->enemy->speed -= patrol_car_drive.deceleration;
        if (v->driver->enemy->speed < 0) {
            v->driver->enemy->speed = 0;
        }
    }
    if (!(v->driver->enemy->flags & ENEMY_AIRBORNE) &&
        v->driver->enemy->speed == 0 && v->driver->enemy->vertical_speed == 0) {
        v->driver->steer = 0;
    }
}

void patrol_car_enter_impact(PatrolCar *v)
{
    switch (v->state) {
    case CAR_IMPACT:
    case CAR_DETAIL_A:
    case CAR_DETAIL_B:
    case CAR_TURNED_A:
    case CAR_TURNED_B:
    case CAR_FINISH_TURN_A:
    case CAR_FINISH_TURN_B:
        slow_vehicle_patrol_car(v);
        break;
    default:
        if (!(v->driver->enemy->flags & VEHICLE_ACTION_STARTED)) {
            v->state = CAR_IMPACT;
        }
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_patrol_car;
        break;
    }
    if (v->driver->enemy->flags & ENEMY_OBSTACLE) {
        v->driver->enemy->speed = 3;
    }
}

void patrol_car_enter_selected(PatrolCar *v)
{
    switch (v->state) {
    case CAR_IMPACT:
    case CAR_DETAIL_A:
    case CAR_DETAIL_B:
    case CAR_TURNED_A:
    case CAR_TURNED_B:
    case CAR_FINISH_TURN_A:
    case CAR_FINISH_TURN_B:
        slow_vehicle_patrol_car(v);
        break;
    default:
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_patrol_car;
        v->state = v->selected_state;
        break;
    }
}

void patrol_car_stop(PatrolCar *v)
{
    v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE;
    if (v->driver->enemy->speed != 0) {
        v->driver->steer = steer_driver_patrol_car;
        v->driver->enemy->speed -= patrol_car_drive.deceleration;
        if (v->driver->enemy->speed < 0) {
            v->driver->enemy->speed = 0;
        }
    } else {
        v->driver->enemy->flags |= VEHICLE_ACTION_COMPLETE;
        v->driver->steer = 0;
    }
}

#pragma opt_common_subs off

void patrol_car_turn_sound(PatrolCar *v)
{
    if (!v->turn_sound) {
        float pick = rand() / RAND_RANGE;
        int sound;

        if (pick < 0.33F) {
            sound = 0xb0000;
        } else if (pick < 0.67F) {
            sound = 0xb0001;
        } else {
            sound = 0xb0002;
        }
        v->turn_sound =
            play_enemy_sound(&v->task, &v->driver->enemy->position, sound);
        v->driver->action = DRIVER_COAST;
    }
}
