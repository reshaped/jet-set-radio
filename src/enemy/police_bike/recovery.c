#include "runtime.h"
#include "enemy/police_bike/police_bike.h"

void police_bike_advance_recovery(PoliceBike *v)
{
    if (v->state == BIKE_POSE_LOOP) {
        v->state = BIKE_POSE_FINISH;
    }
}

void police_bike_stop(PoliceBike *v)
{
    v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE;
    if (v->driver->enemy->speed != 0) {
        v->driver->steer = steer_driver_police_bike;
        v->driver->enemy->speed -= police_bike_drive.deceleration;
        if (v->driver->enemy->speed < 0) {
            v->driver->enemy->speed = 0;
        }
    } else {
        v->driver->enemy->flags |= VEHICLE_ACTION_COMPLETE;
        v->driver->steer = 0;
    }
}

void police_bike_enter_selected(PoliceBike *v)
{
    switch (v->state) {
    case BIKE_IMPACT_C:
    case BIKE_IMPACT_D:
        slow_vehicle_police_bike(v);
        break;
    default:
        v->driver->enemy->flags |= VEHICLE_PAUSE_ROUTE | VEHICLE_ACTION_STARTED;
        v->driver->steer = steer_driver_police_bike;
        v->state = v->selected_state;
        break;
    }
}

#pragma opt_common_subs off

void police_bike_turn_sound(PoliceBike *v)
{
    if (!v->turn_sound) {
        float pick = rand() / RAND_RANGE;
        int sound;

        if (pick < 0.33F) {
            sound = 0xc0003;
        } else if (pick < 0.67F) {
            sound = 0xc0004;
        } else {
            sound = 0xc0005;
        }
        v->turn_sound =
            play_enemy_sound(&v->task, &v->driver->enemy->position, sound);
        v->driver->action = DRIVER_COAST;
    }
}
