#include "enemy/pedestrians/npc_routes.h"
#include "event_handlers.h"
#include "stages/stage_parents.h"
#pragma opt_common_subs off
#include "object/mission_set.h"
#include "stages/stage_time.h"
#include "stages/group.h"

void init_slot_events(Task *parent)
{
}

void clear_slot_events(Task *parent)
{
}

void *mission_slot_entry(int index)
{
    void **table = mission_slot_table();
    return table ? table[index] : 0;
}

#ifdef NONMATCHING
static int valid_npc_cell(int cell)
{
    return cell >= 0 && cell < stage_cell_count && cell < NPC_CELL_CAPACITY;
}
#endif

#define EVENT_SLOT(owner, offset)                                              \
    (*(Task **)((char *)(owner)->cells + (offset)))

void set_stage_slot(Task *parent, StageEvent *event)
{
    StageGroupTask *stage = (StageGroupTask *)parent;
    NpcCellTasks *owner = (NpcCellTasks *)find_task(TASK_EVENT_SLOTS);
    if (stage->npc_groups && owner) {
        StageEventData *data = &event->data;
#ifdef NONMATCHING
        if (!valid_npc_cell(data->values[1]) || data->values[0] < 0) {
            return;
        }
#endif
        void *entry = mission_slot_entry(data->values[0]);
        int cell = data->values[1];
        unsigned offset = cell * sizeof(Task *);
        if (EVENT_SLOT(owner, offset)) {
            if (stage->npc_groups[cell] == entry) {
                return;
            }
            delete_task(EVENT_SLOT(owner, offset));
            /* @bug the US release leaves the cell's slot pointing at the
             * deleted group unless a new group replaces it */
#if defined(NONMATCHING) || defined(JGR_JP) || defined(JGR_EU)
            EVENT_SLOT(owner, offset) = 0;
#endif
        }
        if (entry && cell_sees(get_stage_cell(), cell)) {
            owner->cells[cell] = create_npc_group(&owner->task, entry);
        }
        stage->npc_groups[cell] = entry;
    }
}

void delete_stage_slot(Task *parent, StageEvent *event)
{
    StageGroupTask *stage = (StageGroupTask *)parent;
    NpcCellTasks *owner = (NpcCellTasks *)find_task(TASK_EVENT_SLOTS);
    if (stage->npc_groups && owner) {
        int cell = event->data.values[0];
#ifdef NONMATCHING
        if (!valid_npc_cell(cell)) {
            return;
        }
#endif
        unsigned offset = cell * sizeof(Task *);
        if (EVENT_SLOT(owner, offset)) {
            delete_task(EVENT_SLOT(owner, offset));
            EVENT_SLOT(owner, offset) = 0;
        }
        stage->npc_groups[cell] = 0;
    }
}

void unused_slot_event(Task *parent, StageEvent *event)
{
}
