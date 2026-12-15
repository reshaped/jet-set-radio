#include "enemy/tank/effect.h"
#include "enemy/enemy_impact.h"

void finish_tank_effect(Task *task)
{
    TankEffect *effect = (TankEffect *)task;

    create_enemy_impact_effect(&effect->position, IMPACT_TANK);
    delete_task(task);
}

void move_tank_effect(Task *task)
{
    TankEffect *effect = (TankEffect *)task;

    effect->position.x += effect->direction.x * effect->speed;
    effect->position.y += effect->direction.y * effect->speed;
    effect->position.z += effect->direction.z * effect->speed;
}
