#include "enemy/sedan/sedan.h"

#pragma opt_propagation off

void apply_action_sedan(Sedan *v)
{
    EnemyTask *enemy = v->driver->enemy;

    if ((enemy->flags & VEHICLE_ACTION_COMPLETE) && enemy->speed == 0) {
        return;
    }
    if (enemy->flags & ENEMY_OBSTACLE) {
        v->driver->action = CAR_ENTER_IMPACT;
    }
#ifdef NONMATCHING
    if (v->driver->action >= SEDAN_ACTION_COUNT) {
        return;
    }
#endif
    sedan_actions[v->driver->action](v);
}
