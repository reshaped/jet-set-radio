#include "enemy/pedestrians/npc_routes.h"
#include "stages/benten/district.h"
#include "stages/reactive_prop.h"
#include "stages/models.h"

void enter_stage3_cell(Task *task, int cell);
void leave_stage3_cell(Task *task, int cell);

/* common subexpression elimination is off for change_stage3_objects,
 * enter_stage3_cell and leave_stage3_cell */
#pragma opt_common_subs off
void change_stage3_objects(Task *task, int cell, int previous)
{
    int *visible;
    if (cell >= 0) {
        if (!cell_sees(previous, cell)) {
            enter_stage3_cell(task, cell);
        }
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            if (!cell_sees(previous, *visible)) {
                enter_stage3_cell(task, *visible);
            }
            ++visible;
        }
    }
    /* this leaves each cell the previous cell sees that cell doesn't, but
     * never the previous cell itself. its objects stay even when cell can't
     * see it */
    if (previous >= 0) {
        visible = stage_visibility[previous].visible;
        while (*visible >= 0) {
            if (!cell_sees(cell, *visible)) {
                leave_stage3_cell(task, *visible);
            }
            ++visible;
        }
    }
}

void enter_stage3_cell(Task *task, int cell)
{
    spawn_stage3_npc_group(task, cell);
    spawn_stage3_group3(task, cell);
    spawn_stage3_group5(task, cell);
    spawn_stage3_group7(task, cell);
}

void leave_stage3_cell(Task *task, int cell)
{
    delete_stage3_npc_group(task, cell);
    delete_stage3_group3(task, cell);
    delete_stage3_group5(task, cell);
    delete_stage3_group7(task, cell);
}

#pragma opt_common_subs on
void spawn_stage3_npc_group(Task *task, int cell)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    NpcCellTasks *manager = (NpcCellTasks *)find_task(TASK_EVENT_SLOTS);
    void **groups;
    if (manager) {
        groups = stage->npc_groups;
        if (groups && groups[cell] && !manager->cells[cell]) {
            manager->cells[cell] =
                create_npc_group(&manager->task, groups[cell]);
        }
    }
}

void delete_stage3_npc_group(Task *task, int cell)
{
    NpcCellTasks *manager = (NpcCellTasks *)find_task(TASK_EVENT_SLOTS);
    if (manager && manager->cells[cell]) {
        delete_task(manager->cells[cell]);
        manager->cells[cell] = 0;
    }
}

static inline StageObjectPlacement ***group7_lists(Task *task)
{
    return ((StageGroupTask *)task)->cell_objects;
}

void spawn_stage3_group7(Task *task, int cell)
{
    Task *parent = find_task(TASK_CELL_OBJECTS);
    StageObjectPlacement **list, *p;
    if (parent && group7_lists(task)) {
        list = group7_lists(task)[cell];
        if (list) {
            while ((p = *list) != 0) {
                if (!p->task) {
                    int id = p->index;
#ifdef NONMATCHING
                    if (id < 0 || id >= 10) {
                        id = 0;
                    }
#else
                    /* @bug IDs 10 to 12 pass, and read past the end of the
                     * eight group 7 tables of 10 entries */
                    if (id < 0 || id > 12) {
                        id = 0;
                    }
#endif
                    p->task = create_reactive_prop(
                        parent, stage3_group7_models[id],
                        stage3_group7_alt_models[id],
                        stage3_group7_textures[id], stage3_group7_b_models[id],
                        stage3_group7_b_alt_models[id],
                        stage3_group7_b_textures[id], stage3_group7_motion,
                        stage3_group7_c_models[id],
                        stage3_group7_c_alt_models[id],
                        stage3_group7_c_textures[id], 0,
                        stage3_group7_collision[id],
                        stage3_group7_alt_collision[id],
                        stage3_group7_reacts_to_motion_tag[id],
                        stage3_group7_priority[id],
                        stage3_group7_reacts_to_delayed_release_tag[id],
                        stage3_group7_sway_enabled[id], p);
                }
                ++list;
            }
        }
    }
}

void delete_stage3_group7(Task *task, int cell)
{
    StageObjectPlacement **list, *p;
    if (find_task(TASK_CELL_OBJECTS) && group7_lists(task)) {
        list = group7_lists(task)[cell];
        if (list) {
            while ((p = *list) != 0) {
                if (p->task) {
                    delete_task(p->task);
                    p->task = 0;
                }
                ++list;
            }
        }
    }
}

void clear_stage3_group7(Task *task, int cell)
{
    StageObjectPlacement **list, *p;
    if (group7_lists(task)) {
        list = group7_lists(task)[cell];
        if (list) {
            while ((p = *list) != 0) {
                if (p->task) {
                    p->task = 0;
                }
                ++list;
            }
        }
    }
}
