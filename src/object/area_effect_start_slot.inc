/* one kind's start_slot, for the includer's EFFECT_ID. the slot and its
 * pickups take task IDs from FIRST_SLOT to LAST_SLOT. PICKUP, INIT, UPDATE,
 * DRAW and DESTROY name the pickup's type and callbacks */
#include "object/area_pickup.h"
#include "object/area_spawn_call.h"

void slot_update(Task *task);
void slot_destroy(Task *task);
void slot_init(Task *task);

static inline void store_slot(EffectParent *effects, unsigned offset,
                              Task *task)
{
    *(Task **)((char *)&effects->slots + offset) = task;
}

static inline EffectSpawn **spawn_list(unsigned offset)
{
    return *(EffectSpawn ***)((char *)spawns + offset);
}

/* the spawn INIT takes. spray cans, which test no disabled flag, read it
 * from the list again */
#if EFFECT_ID == TASK_SPRAY_CANS
#define SPAWN_ARG (*list)
#else
#define SPAWN_ARG spawn
#endif

void start_slot(Task *parent, unsigned area)
{
    (void)parent;
    if (!suspended && area < PASSAGE && spawns) {
        EffectSpawn **list;
        EffectParent *effects;
        unsigned offset;

        effects = (EffectParent *)find_task(EFFECT_ID);
        if (!effects) {
            return;
        }

        offset = area * sizeof(Task *);
        if (!effect_slot(effects, offset)) {
            unsigned start = FIRST_SLOT, end = LAST_SLOT;
            int id = reserve_task_id(start, end);

            if (id >= 0) {
                store_slot(effects, offset,
                           create_task(&effects->task, slot_update, 0,
                                       slot_init, slot_destroy, sizeof(Task),
                                       id, 0));
            }
            if (effect_slot(effects, offset) &&
                (list = spawn_list(offset)) != 0) {
                unsigned last = LAST_SLOT, first = FIRST_SLOT;
                EffectSpawn *spawn;

                for (; (spawn = *list) != 0; ++list) {
#if EFFECT_ID != TASK_SPRAY_CANS
                    if (spawn->disabled) {
                        continue;
                    }
#endif
                    id = reserve_task_id(first, last);
                    if (id >= 0) {
                        START_TASK_WITH_ARG(effect_slot(effects, offset),
                                            (TaskCallback)UPDATE,
                                            (TaskCallback)DRAW, (TaskInit)INIT,
                                            (TaskCallback)DESTROY,
                                            sizeof(PICKUP), id, SPAWN_ARG, 0);
                    }
                }
            }
        }
    }
}
