#include "enemy/tank/tank.h"

void register_tank_stationary_collision(Tank *tank)
{
    register_collision_motion(tank->collision, tank->pose, 0, &tank->hits,
                              tank->task.id, 0);
}
