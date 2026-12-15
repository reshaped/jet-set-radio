#include <assert.h>
#include <limits.h>
#include "enemy/pedestrians/npc_routes.h"
#include "object/mission_set.h"
#include "stages/event_crossings.h"
#include "stages/event_handlers.h"
#include "stages/group.h"
#include "stages/reactive_prop.h"
#include "stages/stage_targets.h"

int stage_cell_count = 2;
static NpcCellTasks manager;
static Task npc;
static int visible, deletions;
static int placements[2];
static void *entries[] = {&placements[0], &placements[1]};
static CrossingEvent *crossings;

Task *find_task(int id)
{
    assert(id == TASK_EVENT_SLOTS);
    return &manager.task;
}

Task *create_npc_group(Task *parent, void *entry)
{
    assert(parent == &manager.task && entry == entries[0]);
    return &npc;
}

void delete_task(Task *task)
{
    assert(task == &npc && !deletions);
    ++deletions;
}

void **mission_slot_table(void)
{
    return entries;
}

int get_stage_cell(void)
{
    return 0;
}

int cell_sees(int cell, int target)
{
    assert(cell == 0 && target == 1);
    return visible;
}

CrossingEvent *stage_crossing_events(void)
{
    return crossings;
}

static void test_npc_replacement(void)
{
    void *groups[2] = {0};
    StageGroupTask stage = {.npc_groups = groups};
    StageEvent event = {.data.values = {0, 1}};

    visible = 1;
    set_stage_slot(&stage.task, &event);
    assert(manager.cells[1] == &npc && groups[1] == entries[0]);
    set_stage_slot(&stage.task, &event);
    assert(!deletions);

    visible = 0;
    event.data.values[0] = 1;
    set_stage_slot(&stage.task, &event);
    assert(deletions == 1 && !manager.cells[1] && groups[1] == entries[1]);
    delete_stage_slot(&stage.task, &event);
    assert(!groups[1] && deletions == 1);

    /* in the port, a cell past the stage's count or below zero changes
     * nothing */
    event.data.values[1] = stage_cell_count;
    set_stage_slot(&stage.task, &event);
    event.data.values[0] = -1;
    delete_stage_slot(&stage.task, &event);
    assert(!groups[0] && !groups[1] && deletions == 1);
}

static void test_crossing_mask(void)
{
    CellQuad quad = {0};
    CrossingEvent list[] = {{.shape = &quad}, {.shape = &quad}, {0}};
    StageEvent event = {.data.values = {1, 3}};

    set_crossing_mask(0, &event);
    crossings = list;
    set_crossing_mask(0, &event);
    assert(!list[0].mask && list[1].mask == 3);
    /* in the port, an index at or past the list's end changes nothing */
    event.data.values[0] = 2;
    set_crossing_mask(0, &event);
    event.data.values[0] = INT_MAX;
    set_crossing_mask(0, &event);
    event.data.values[0] = -1;
    set_crossing_mask(0, &event);
    assert(!list[0].mask && list[1].mask == 3 && !list[2].mask);
    crossings = 0;
}

static void test_target_anchor(void)
{
    ReactiveProp prop = {0};
    PropAnchor anchor = {.prop = &prop};
    TargetAnchor placement = {.task = &anchor.task};
    float (*matrix)[4] = 0;

    assert(target_anchor_matrix(&matrix, &placement) == -1);
    prop.sway_enabled = 1;
    assert(target_anchor_matrix(&matrix, &placement) == 0);
    assert(matrix == prop.task.matrix);
    prop.state = 2;
    assert(target_anchor_matrix(&matrix, &placement) == 2);
    prop.settled = 1;
    assert(target_anchor_matrix(&matrix, &placement) == -1);
    anchor.prop = 0;
    assert(target_anchor_matrix(&matrix, &placement) == -1);
}

int main(void)
{
    test_target_anchor();
    test_npc_replacement();
    test_crossing_mask();
    return 0;
}
