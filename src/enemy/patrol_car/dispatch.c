#include "enemy/patrol_car/patrol_car.h"

#pragma opt_propagation off

void apply_action_patrol_car(PatrolCar *v)
{
    EnemyTask *enemy = v->driver->enemy;

    if ((enemy->flags & VEHICLE_ACTION_COMPLETE) && enemy->speed == 0) {
        return;
    }
    if (enemy->flags & ENEMY_OBSTACLE) {
        v->driver->action = CAR_ENTER_IMPACT;
    }
#ifdef NONMATCHING
    if (v->driver->action >= PATROL_CAR_ACTION_COUNT) {
        return;
    }
#endif
    patrol_car_actions[v->driver->action](v);
}
