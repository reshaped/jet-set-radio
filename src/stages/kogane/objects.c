#include "enemy/pedestrians/npc_routes.h"
#pragma opt_common_subs off
#include "object/area.h"
#include "stages/group.h"
#include "stages/reactive_prop.h"
#include "stages/kogane/spawn.h"
#include "stages/kogane/district.h"
#include "stages/object_models.h"

void enter_stage2_cell(Task *task, int cell);
void leave_stage2_cell(Task *task, int cell);
void spawn_stage2_npc_group(Task *task, int cell);
void delete_stage2_npc_group(Task *task, int cell);
void spawn_stage2_group6(Task *task, int cell);
void delete_stage2_group6(Task *task, int cell);
void clear_stage2_group6(Task *task, int cell);
void spawn_stage2_group3(Task *task, int cell);
void delete_stage2_group3(Task *task, int cell);
void clear_stage2_group3(Task *task, int cell);

void delete_stage2_objects(Task *task)
{
    unsigned cell;
    for (cell = 0; cell < STAGE2_CELL_COUNT; ++cell) {
        delete_stage2_npc_group(task, cell);
        delete_stage2_group6(task, cell);
        delete_stage2_group3(task, cell);
    }
}

void clear_stage2_objects(Task *task)
{
    unsigned cell;
    for (cell = 0; cell < STAGE2_CELL_COUNT; ++cell) {
        clear_stage2_group6(task, cell);
        clear_stage2_group3(task, cell);
    }
}

void change_stage2_objects(Task *task, int cell, int old)
{
    int *visible;
    if (old >= 0) {
        if (!cell_sees(cell, old)) {
            leave_stage2_cell(task, old);
        }
        visible = stage_visibility[old].visible;
        while (*visible >= 0) {
            if (!cell_sees(cell, *visible)) {
                leave_stage2_cell(task, *visible);
            }
            ++visible;
        }
    }
    if (cell >= 0) {
        if (!cell_sees(old, cell)) {
            enter_stage2_cell(task, cell);
        }
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            if (!cell_sees(old, *visible)) {
                enter_stage2_cell(task, *visible);
            }
            ++visible;
        }
    }
}

void enter_stage2_cell(Task *task, int cell)
{
    spawn_stage2_npc_group(task, cell);
    spawn_stage2_group6(task, cell);
    spawn_stage2_group3(task, cell);
}

void leave_stage2_cell(Task *task, int cell)
{
    delete_stage2_npc_group(task, cell);
    delete_stage2_group6(task, cell);
    delete_stage2_group3(task, cell);
}

#pragma opt_common_subs on
void spawn_stage2_npc_group(Task *task, int cell)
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

void delete_stage2_npc_group(Task *task, int cell)
{
    NpcCellTasks *manager = (NpcCellTasks *)find_task(TASK_EVENT_SLOTS);
    if (manager && manager->cells[cell]) {
        delete_task(manager->cells[cell]);
        manager->cells[cell] = 0;
    }
}

static inline Stage2Placement ***group6_lists(Task *task)
{
    return ((StageGroupTask *)task)->cell_objects;
}

void spawn_stage2_group6(Task *task, int cell)
{
    Task *parent = find_task(TASK_CELL_OBJECTS);
    Stage2Placement **list, *p;
    if (parent && group6_lists(task)) {
        list = group6_lists(task)[cell];
        if (list) {
            while ((p = *list) != 0) {
                if (!p->task && p->index >= 0) {
                    p->task = create_reactive_prop(
                        parent, stage2_group6_models[0],
                        stage2_group6_alt_models[0], stage2_group6_textures[0],
                        0, 0, 0, 0, 0, 0, 0, 0, stage2_group6_collision[0], 0,
                        0, 0, 0, 0, p);
                }
                ++list;
            }
        }
    }
}

void delete_stage2_group6(Task *task, int cell)
{
    Stage2Placement **list, *p;
    if (find_task(TASK_CELL_OBJECTS) && group6_lists(task)) {
        list = group6_lists(task)[cell];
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

void clear_stage2_group6(Task *task, int cell)
{
    Stage2Placement **list, *p;
    if (group6_lists(task)) {
        list = group6_lists(task)[cell];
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

/* group 3 props switch to their LOD models beyond 160 units of the camera */
#define LOD_DISTANCE_SQ 25600.0F

/* the STAGE2_PARENT placements of the cell's group 3 row spawn their areas
 * first. each new area links the row's STAGE2_LINKED placements that lie
 * inside it. a later area's link replaces an earlier one's. then each
 * placement still without a task runs its factory */
void spawn_stage2_group3(Task *task, int cell)
{
    Task *parent = find_task(TASK_STAGE_EFFECTS);
    Stage2Placement *p, *q;
    int id;

    if (parent) {
        stage_object_models = stage2_group3_models;
        stage_object_textures = stage2_group3_textures;
        stage_object_lod_models = stage2_group3_lod_models;
        stage_object_lod_textures = stage2_group3_lod_textures;
        stage_object_collision = stage2_group3_collision;
        stage_object_lod_distance_squared = LOD_DISTANCE_SQ;
        p = stage2_group3_cells[cell];
        if (p) {
            while (p->index > -2L) {
                id = p->index;
                if (PLACEMENT_INDEX(id, stage2_object_types) && !p->task &&
                    stage2_object_types[id] == STAGE2_PARENT) {
                    p->task = create_area(parent, p);
                    if (p->task) {
                        q = stage2_group3_cells[cell];
                        while (q->index > -2L) {
                            if (PLACEMENT_INDEX(q->index,
                                                stage2_object_types) &&
                                stage2_object_types[q->index] ==
                                    STAGE2_LINKED &&
                                area_contains_point(p, q)) {
                                q->data.linked = p->task;
                                q->flags |= PLACEMENT_LINKED;
                            }
                            ++q;
                        }
                    }
                }
                ++p;
            }
            p = stage2_group3_cells[cell];
            while (placement_in_row(p)) {
                id = p->index;
                if (PLACEMENT_INDEX(id, stage2_object_types) && !p->task &&
                    stage2_factories[id]) {
                    p->task = stage2_factories[id](parent, p,
                                                   stage2_factory_sounds[id]);
                }
                ++p;
            }
        }
    }
}

static inline void clear_link(Stage2Placement *p)
{
    p->task = 0;
    if (p->flags & PLACEMENT_LINKED) {
        p->flags &= ~PLACEMENT_LINKED;
        /* nothing sets flag 16, which PlacementFlags doesn't name */
        p->flags &= ~16;
        p->data.linked = 0;
    }
}

void delete_stage2_group3(Task *task, int cell)
{
    Stage2Placement *p;
    if (find_task(TASK_STAGE_EFFECTS)) {
        p = stage2_group3_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                if (p->task) {
                    delete_task(p->task);
                    clear_link(p);
                }
                ++p;
            }
        }
    }
}

void clear_stage2_group3(Task *task, int cell)
{
    Stage2Placement *p = stage2_group3_cells[cell];
    if (p) {
        while (placement_in_row(p)) {
            if (p->task) {
                clear_link(p);
            }
            ++p;
        }
    }
}
