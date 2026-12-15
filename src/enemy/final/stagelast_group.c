#include "stages/models.h"
#include "enemy/final/stagelast_group.h"
#include "task/pool.h"

void create_group_target(Task *parent, StageObject *object, int index)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    GroupTarget *group = (GroupTarget *)create_task_with_arg(
        parent, (TaskCallback)update_group_target, draw_group_target,
        (TaskInit)init_group_target, (TaskCallback)destroy_group_target,
        sizeof(GroupTarget), id, (void *)index, TASK_WHEN_BUSY);
    group->target = create_standard_target(object);
}

void init_group_target(GroupTarget *group, void *arg)
{
    int index = (int)arg;
    group->index = index;
    group->delay = 0;
    group->model = stagelast_group_models[index];
    group->textures = stagelast_group_textures[index];
    group->motion = stagelast_group_motions[index];
    group->collision_motion = stagelast_group_collision_motions[index];
    group->base = 0;
    group->collision_base = 0;
    group->overlay_frame = 0;
    group->base_frame = 0;
    group->collision = create_collision_group(stagelast_group_collision[index]);
    group->hits = 0;
    group->alternate_model = stagelast_group_alt_models[index];
    group->target = 0;
    group->effect = player_effect_models[17];
    group->effect_motion = player_effect_motions[17];
    group->effect_frame = 0;
    group->completion_sound = 0;
}

void destroy_group_target(GroupTarget *group)
{
    free_collision_group(group->collision);
    free_if_nonnull(group->target);
    if (group->base) {
        syFree(group->motion);
    }
    if (group->collision_base) {
        syFree(group->collision_motion);
    }
}
