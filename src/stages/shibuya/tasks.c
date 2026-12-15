#include "enemy/pedestrians/npc_routes.h"
#pragma opt_common_subs off
#include "stages/stage_cells.h"
#include "stages/group.h"
#include "stages/shibuya/spawn.h"
#include "stages/object_models.h"
#include "stages/reactive_prop.h"
#include "stages/models.h"

void enter_stage1_cell(Task *task, int cell);
void leave_stage1_cell(Task *task, int cell);
void spawn_stage1_npc_group(Task *task, int cell);
void delete_stage1_npc_group(Task *task, int cell);
void spawn_stage1_group7(Task *task, int cell);
void delete_stage1_group7(Task *task, int cell);
void clear_stage1_group7(Task *task, int cell);
void spawn_stage1_group4(Task *task, int cell);
void delete_stage1_group4(Task *task, int cell);
void clear_stage1_group4(Task *task, int cell);

void delete_stage1_objects(Task *task)
{
    unsigned cell;
    for (cell = 0; cell < STAGE1_CELL_COUNT; ++cell) {
        delete_stage1_npc_group(task, cell);
        delete_stage1_group7(task, cell);
        delete_stage1_group4(task, cell);
    }
}

void clear_stage1_objects(Task *task)
{
    unsigned cell;
    for (cell = 0; cell < STAGE1_CELL_COUNT; ++cell) {
        clear_stage1_group7(task, cell);
        clear_stage1_group4(task, cell);
    }
}

/* leave old unless cell sees it, and each cell in old's list that cell
 * doesn't see. then enter cell unless old sees it, and each cell in cell's
 * list that old doesn't see. a negative cell or old sees nothing, and is
 * neither left nor entered */
void change_stage1_objects(Task *task, int cell, int old)
{
    int *visible;
    if (old >= 0) {
        if (!cell_sees(cell, old)) {
            leave_stage1_cell(task, old);
        }
        visible = stage_visibility[old].visible;
        while (*visible >= 0) {
            if (!cell_sees(cell, *visible)) {
                leave_stage1_cell(task, *visible);
            }
            ++visible;
        }
    }
    if (cell >= 0) {
        if (!cell_sees(old, cell)) {
            enter_stage1_cell(task, cell);
        }
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            if (!cell_sees(old, *visible)) {
                enter_stage1_cell(task, *visible);
            }
            ++visible;
        }
    }
}

void enter_stage1_cell(Task *task, int cell)
{
    spawn_stage1_npc_group(task, cell);
    spawn_stage1_group7(task, cell);
    spawn_stage1_group4(task, cell);
}

void leave_stage1_cell(Task *task, int cell)
{
    delete_stage1_npc_group(task, cell);
    delete_stage1_group7(task, cell);
    delete_stage1_group4(task, cell);
}

#pragma opt_common_subs on
void spawn_stage1_npc_group(Task *task, int cell)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    NpcCellTasks *manager = (NpcCellTasks *)find_task(TASK_EVENT_SLOTS);
    void **data;
    if (manager) {
        data = stage->npc_groups;
        if (data && data[cell] && !manager->cells[cell]) {
            manager->cells[cell] = create_npc_group(&manager->task, data[cell]);
        }
    }
}

void delete_stage1_npc_group(Task *task, int cell)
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

void spawn_stage1_group7(Task *task, int cell)
{
    Task *parent = find_task(TASK_CELL_OBJECTS);
    StageObjectPlacement **list, *p;
    if (parent && group7_lists(task)) {
        list = group7_lists(task)[cell];
        if (list) {
            while ((p = *list) != 0) {
                if (!p->task && p->index >= 0 &&
                    p->index < STAGE1_GROUP7_COUNT) {
                    int id = p->index;
                    p->task = create_reactive_prop(
                        parent, stage1_group7_models[id],
                        stage1_group7_alt_models[id],
                        stage1_group7_textures[id], stage1_group7_b_models[id],
                        stage1_group7_b_alt_models[id],
                        stage1_group7_b_textures[id], stage1_group7_motion,
                        stage1_group7_c_models[id],
                        stage1_group7_c_alt_models[id],
                        stage1_group7_c_textures[id], 0,
                        stage1_group7_collision[id],
                        stage1_group7_alt_collision[id],
                        stage1_group7_reacts_to_motion_tag[id],
                        stage1_group7_priority[id],
                        stage1_group7_reacts_to_delayed_release_tag[id],
                        stage1_group7_sway_enabled[id], p);
                }
                ++list;
            }
        }
    }
}

void delete_stage1_group7(Task *task, int cell)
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

void clear_stage1_group7(Task *task, int cell)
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

void spawn_stage1_group4(Task *task, int cell)
{
    Task *manager = find_task(TASK_STAGE_EFFECTS);
    StageObjectPlacement *p, **list;
    int id;

    if (manager) {
        stage_object_models = stage1_group4_models;
        stage_object_textures = stage1_group4_textures;
        stage_object_collision = stage1_group4_collision;
        list = stage1_group4_cells[cell];
        if (list) {
            while ((p = *list) != 0) {
                id = p->index;
                if (id >= 0 && !p->task) {
                    Task *parent = id == SHIBUYA_KEYED ? task : manager;
                    if (stage1_factories[id]) {
                        p->task = stage1_factories[id](
                            parent, p, stage1_factory_sounds[id]);
                    }
                }
                ++list;
            }
        }
    }
}

/* copy and constant propagation are off for the two functions below.
 * neither substitutes ~16 for keep in its loop's AND */
#pragma opt_propagation off
void delete_stage1_group4(Task *task, int cell)
{
    StageObjectPlacement **list;
    int keep;
    StageObjectPlacement *p;
    if (find_task(TASK_STAGE_EFFECTS)) {
        list = stage1_group4_cells[cell];
        if (list) {
            keep = ~16;
            while ((p = *list) != 0) {
                if (p->task) {
                    delete_task(p->task);
                    p->task = 0;
                    p->flags &= keep;
                }
                ++list;
            }
        }
    }
}

void clear_stage1_group4(Task *task, int cell)
{
    StageObjectPlacement **list;
    int keep;
    StageObjectPlacement *p;
    list = stage1_group4_cells[cell];
    if (list) {
        keep = ~16;
        while ((p = *list) != 0) {
            if (p->task) {
                p->task = 0;
                p->flags &= keep;
            }
            ++list;
        }
    }
}
