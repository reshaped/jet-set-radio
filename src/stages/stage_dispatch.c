#include "enemy/pedestrians/npc_routes.h"
#include "stages/stage_parents.h"
#include "stages/resources.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "shine_stage.h"
#endif

enum GroupStep { GROUP_START, GROUP_RUN, GROUP_FINISH };

void init_stage_command(Task *parent, Command *cmd);
void destroy_stage_command(Command *cmd);
void draw_stage_command(Command *cmd);

#pragma opt_common_subs off
static inline void create_effect_parent(Task *parent, int id,
                                        TaskCallback update, unsigned size)
{
    if (!find_task(id)) {
        create_task(parent, update, 0, 0, 0, size, id, 0);
    }
}

void init_stage_group(Task *task, int group)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    unsigned i;
    Task *parent;

    stage->step = GROUP_START;
    stage->group = group;
    for (i = 0; i < GROUP_EFFECT_COUNT; ++i) {
        stage->effects[i] = 0;
    }

    stage_object_state = 0;
    stage_object_model_a = 0;
    stage_object_texture_a = 0;
    stage_object_motion_a = 0;
    stage_object_model_b = 0;
    stage_object_texture_b = 0;
    stage_object_motion_b = 0;
    stage_object_model_d = 0;
    stage_object_texture_d = 0;
    stage_object_reserved = 0;

    parent = find_task(TASK_HUD_ROOT);
    if (parent) {
        create_effect_parent(parent, TASK_SPRAY_CANS, update_spray_cans_parent,
                             0x84);
        create_effect_parent(parent, TASK_HEALTH_PICKUPS,
                             update_health_pickups_parent, 0x84);
        create_effect_parent(parent, TASK_GRAFFITI_PICKUPS,
                             update_graffiti_pickups_parent, 0x84);
        create_effect_parent(parent, TASK_ENEMY_PARENT,
                             update_event_enemies_parent, 0x84);
        create_effect_parent(parent, TASK_EVENT_SLOTS,
                             update_event_slots_parent, sizeof(NpcCellTasks));
        create_effect_parent(parent, TASK_STAGE_EFFECTS,
                             update_stage_effects_parent, 0x26c);
        create_effect_parent(parent, TASK_EVENT_OBJECTS,
                             update_event_objects_parent, sizeof(Task));
        create_effect_parent(parent, TASK_EVENT_MODELS,
                             update_event_models_parent, sizeof(Task));
        create_effect_parent(parent, TASK_SELECTION_EVENTS,
                             update_selection_events_parent, sizeof(Task));
    }
    /* the target, cell object and display parents are the stage's own
     * children, so deleting the stage deletes them. destroy_stage_group
     * deletes the parents above */
    create_effect_parent(task, TASK_TARGETS, update_targets_parent, 0x84);
    create_effect_parent(task, TASK_CELL_OBJECTS, update_cell_objects_parent,
                         0x26c);
    create_effect_parent(task, TASK_STAGE_DISPLAYS,
                         update_stage_displays_parent, sizeof(Task));

    if (stage_group_init[group]) {
        stage_group_init[group](task);
    }
}

#pragma opt_common_subs on

static inline void delete_effect_parent(int id)
{
    Task *task = find_task(id);

    if (task) {
        delete_task(task);
    }
}

void destroy_stage_group(Task *task)
{
    int group = ((StageGroupTask *)task)->group;

#if defined(DREAMCAST) && SHINE_SCENERY
    shine_stage_unload();
#endif
    delete_effect_parent(TASK_SPRAY_CANS);
    delete_effect_parent(TASK_HEALTH_PICKUPS);
    delete_effect_parent(TASK_GRAFFITI_PICKUPS);
    delete_effect_parent(TASK_ENEMY_PARENT);
    delete_effect_parent(TASK_EVENT_SLOTS);
    delete_effect_parent(TASK_STAGE_EFFECTS);
    delete_effect_parent(TASK_EVENT_OBJECTS);
    delete_effect_parent(TASK_EVENT_MODELS);
    delete_effect_parent(TASK_SELECTION_EVENTS);
    delete_effect_parent(TASK_STAGE5_MOTION);
    if (stage_group_destroy[group]) {
        stage_group_destroy[group](task);
    }
}

void update_stage_group(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int group;

    if (queue_busy) {
        return;
    }
    group = stage->group;
    switch (stage->step) {
    case GROUP_START:
        if (stage_group_start[group]) {
            stage_group_start[group](task);
        }
#if defined(DREAMCAST) && SHINE_SCENERY
        shine_stage_bind(group);
#endif
        ++stage->step;
        /* fall through */
    case GROUP_RUN:
        if (stage_group_update[group] && stage_group_update[group](task) >= 0) {
            ++stage->step;
        }
        create_command(task, draw_stage_command, init_stage_command,
                       destroy_stage_command, sizeof(StageGroupChild));
        break;
    case GROUP_FINISH:
        if (stage_group_finish[group]) {
            stage_group_finish[group](task);
        }
        delete_task(task);
        break;
    }
}

void draw_stage_group(Task *task)
{
    int group = ((StageGroupTask *)task)->group;

    if (((StageGroupTask *)task)->step == GROUP_RUN &&
        stage_group_draw[group]) {
        stage_group_draw[group](task);
    }
}

void init_stage_command(Task *parent, Command *cmd)
{
    StageGroupChild *child = (StageGroupChild *)cmd;
    int group = ((StageGroupTask *)parent)->group;

    child->parent = parent;
    child->group = group;
    if (stage_group_init_child[group]) {
        stage_group_init_child[group](cmd);
    }
}

void destroy_stage_command(Command *cmd)
{
    int group = ((StageGroupChild *)cmd)->group;

    if (stage_group_destroy_child[group]) {
        stage_group_destroy_child[group](cmd);
    }
}

void draw_stage_command(Command *cmd)
{
    int group = ((StageGroupChild *)cmd)->group;

    if (stage_group_draw_child[group]) {
        stage_group_draw_child[group](cmd);
    }
}
