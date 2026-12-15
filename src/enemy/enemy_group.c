/* a group frees the target that attach_enemy_target made for it */
#include "enemy/enemy_group.h"
#include "sound/effect_ids.h"
#include "stages/stage_targets.h"

void init_enemy_group(Task *task)
{
    EnemyGroup *group = (EnemyGroup *)task;
    group->state = ENEMY_GROUP_LOAD;
    group->target = 0;
}

void destroy_enemy_group(Task *task)
{
    EnemyGroup *group = (EnemyGroup *)task;
    if (group->target) {
        free_if_nonnull(group->target);
    }
    free_effect_id(task->id);
}
