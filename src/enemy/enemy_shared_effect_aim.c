#include "collision/segment_call.h"
#include "motion/angles.h"
#include "enemy/enemy_shared_effect.h"

void enemy_shared_effect_aim(Task *task)
{
    EnemyEffect *e = EFFECT(task);
    Vec3 delta;
    Angles rotation;
    delta.x = e->target.x - e->position.x;
    delta.y = e->target.y - e->position.y;
    delta.z = e->target.z - e->position.z;
    aim_toward_vector(&rotation, &delta, ANGLE_HALF_TURN);
    REGISTER_SEGMENT(e->segment, &e->position, &e->target, &e->line_hit,
                     task->id, 3);
    e->state = BEAM_CHECK_LINE;
}
