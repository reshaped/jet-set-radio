#include "stages/models.h"
#include "enemy/final/stagelast_alt.h"

int stagelast_contact, stagelast_phase;

void init_stagelast_alt(Task *task);
void destroy_stagelast_alt(LastGroup *group);

void create_stagelast_alt(Task *parent, StageObject *object)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    LastGroup *group = (LastGroup *)create_task(
        parent, (TaskCallback)update_stagelast_alt, draw_stagelast_alt,
        init_stagelast_alt, (TaskCallback)destroy_stagelast_alt,
        sizeof(LastGroup), id, TASK_WHEN_BUSY);
    if (object) {
        group->target = create_standard_target(object);
    }
}

void init_stagelast_alt(Task *task)
{
    LastGroup *group = (LastGroup *)task;
    group->state = 0;
    group->flags = 0;
    group->model = stagelast_group_models[4];
    group->textures = stagelast_group_textures[4];
    group->motion = stagelast_group_motions[4];
    group->collision_motion = stagelast_group_collision_motions[4];
    group->base = create_collision_group(stagelast_group_collision[4]);
    group->alternate = create_collision_group(stagelast_group_collision[5]);
    group->hits = 0;
    group->alternate_model = stagelast_group_alt_models[4];
    group->target = 0;
    group->effect = player_effect_models[17];
    group->effect_motion = player_effect_motions[17];
    group->effect_frame = 0;
    group->reserved = 0;
}

void destroy_stagelast_alt(LastGroup *group)
{
    free_collision_group(group->base);
    free_collision_group(group->alternate);
    if (group->target) {
        free_if_nonnull(group->target);
    }
}
