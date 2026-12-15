#include "collision/segment_call.h"
#include "enemy/enemy_shared_effect.h"

void probe_enemy_effect_ground(Task *task)
{
    EnemyEffect *e = EFFECT(task);
    Vec3 direction;
    Angles angles = enemy_shared_initial_angles;
    float radius = rand() / RAND_RANGE * 10.0F + 5.0F;
    Vec3 top = ((Player *)find_task(TASK_PLAYER))->effect_position;
    Vec3 bottom;

    angles.y = rand() / RAND_RANGE * 65536.0F;
    angles_to_vector(&angles, &direction);
    top.x += direction.x * radius;
    top.y -= 10.0F;
    top.z += direction.z * radius;
    bottom = top;
    top.y += 5.0F;
    bottom.y -= 5.0F;
    REGISTER_LOCAL_SEGMENT(e->segment, LOCAL_POINT(top, 1),
                           LOCAL_POINT(bottom, 0), &e->line_hit, task->id, 3);
}
