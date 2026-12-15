#include "enemy/tank/effect.h"
#include "collision/body_model.h"

void register_tank_effect(Task *task)
{
    TankEffect *effect = (TankEffect *)task;

    register_body_motion(effect->body, 0, 0, &effect->body_hits, task->id, 0);
}
