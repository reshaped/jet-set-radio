/* the cell loader Bantam Street and Grind Square share. the includer
 * defines OBJECT(name) to name its reactive prop table, as
 * stage5_group6_##name does, and renames each function below. a cell's
 * tasks are its NPC group, its placements' and its reactive props' */
#include "enemy/pedestrians/npc_routes.h"
#include "stages/draw56.h"
#include "stages/reactive_prop.h"

/* spawn_objects reads each table at a reactive placement's model ID,
 * unchecked. every prop takes OBJECT(motion) as its track_b, and none has
 * a track_c */
extern Model *OBJECT(models)[], *OBJECT(alt_models)[];
extern Model *OBJECT(b_models)[], *OBJECT(b_alt_models)[];
extern Model *OBJECT(c_models)[], *OBJECT(c_alt_models)[];
extern TextureList *OBJECT(textures)[], *OBJECT(b_textures)[],
    *OBJECT(c_textures)[];
extern CollisionModel *OBJECT(collision)[], *OBJECT(alt_collision)[];

extern Motion *OBJECT(motion);
extern int OBJECT(reacts_to_motion_tag)[], OBJECT(priority)[],
    OBJECT(reacts_to_delayed_release_tag)[], OBJECT(sway_enabled)[];

void enter_cell(Task *task, int cell);
void leave_cell(Task *task, int cell);
void spawn_npc_group(Task *task, int cell);
void delete_npc_group(Task *task, int cell);
void spawn_placements(Task *task, int cell);
void delete_placements(Task *task, int cell);
void spawn_objects(Task *task, int cell);
void delete_objects(Task *task, int cell);

#pragma opt_common_subs off
/* enter cell and each cell in its list, but not one that previous sees.
 * leave each cell in previous's list that cell doesn't see. previous
 * itself is left only if its own list names it */
void change_objects(Task *task, int cell, int previous)
{
    int *visible;

    if (cell >= 0) {
        if (!cell_sees(previous, cell)) {
            enter_cell(task, cell);
        }
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            if (!cell_sees(previous, *visible)) {
                enter_cell(task, *visible);
            }
            ++visible;
        }
    }
    if (previous >= 0) {
        visible = stage_visibility[previous].visible;
        while (*visible >= 0) {
            if (!cell_sees(cell, *visible)) {
                leave_cell(task, *visible);
            }
            ++visible;
        }
    }
}

void enter_cell(Task *task, int cell)
{
    spawn_npc_group(task, cell);
    spawn_placements(task, cell);
    spawn_objects(task, cell);
}

void leave_cell(Task *task, int cell)
{
    delete_npc_group(task, cell);
    delete_placements(task, cell);
    delete_objects(task, cell);
}

#pragma opt_common_subs on
void spawn_npc_group(Task *task, int cell)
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

void delete_npc_group(Task *task, int cell)
{
    NpcCellTasks *manager = (NpcCellTasks *)find_task(TASK_EVENT_SLOTS);

    if (manager && manager->cells[cell]) {
        delete_task(manager->cells[cell]);
        manager->cells[cell] = 0;
    }
}

void spawn_objects(Task *task, int cell)
{
    Task *parent = find_task(TASK_CELL_OBJECTS);
    StageObjectPlacement **list, *p;
    int id;

    if (parent && ((StageGroupTask *)task)->cell_objects) {
        list = ((StageGroupTask *)task)->cell_objects[cell];
        if (list) {
            while ((p = *list) != 0) {
                if (!p->task) {
                    id = p->index;
                    p->task = create_reactive_prop(
                        parent, OBJECT(models)[id], OBJECT(alt_models)[id],
                        OBJECT(textures)[id], OBJECT(b_models)[id],
                        OBJECT(b_alt_models)[id], OBJECT(b_textures)[id],
                        OBJECT(motion), OBJECT(c_models)[id],
                        OBJECT(c_alt_models)[id], OBJECT(c_textures)[id], 0,
                        OBJECT(collision)[id], OBJECT(alt_collision)[id],
                        OBJECT(reacts_to_motion_tag)[id], OBJECT(priority)[id],
                        OBJECT(reacts_to_delayed_release_tag)[id],
                        OBJECT(sway_enabled)[id], p);
                }
                ++list;
            }
        }
    }
}

void delete_objects(Task *task, int cell)
{
    StageObjectPlacement **list, *p;

    if (find_task(TASK_CELL_OBJECTS) &&
        ((StageGroupTask *)task)->cell_objects) {
        list = ((StageGroupTask *)task)->cell_objects[cell];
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

void clear_objects(Task *task, int cell)
{
    StageObjectPlacement **list, *p;

    if (((StageGroupTask *)task)->cell_objects) {
        list = ((StageGroupTask *)task)->cell_objects[cell];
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
