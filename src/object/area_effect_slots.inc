/* one kind's slot calls, for area_effects.h's EFFECT_ID. the includer
 * names that kind's release and restore calls in RELEASE_SLOTS and
 * RESTORE_SLOTS */
#include "object/area_effects.h"

void stop_area(Task *parent, unsigned area)
{
    requested[area] = 0;
    stop_slot(parent, area);
}

void stop_slot(Task *parent, unsigned area)
{
    if (!suspended && area < PASSAGE) {
        EffectParent *effects = (EffectParent *)find_task(EFFECT_ID);
        if (effects && effects->slots[area]) {
            delete_task(effects->slots[area]);
            effects->slots[area] = 0;
        }
    }
}

void RELEASE_SLOTS(void)
{
    unsigned i;
    Task *parent = find_task(TASK_STAGE);
    for (i = 0; i < AREA_COUNT; ++i) {
        stop_slot(parent, i);
    }
    suspended = 1;
}

void RESTORE_SLOTS(void)
{
    unsigned i;
    Task *parent = find_task(TASK_STAGE);
    suspended = 0;
    for (i = 0; i < AREA_COUNT; ++i) {
        if (requested[i]) {
            start_slot(parent, i);
        }
    }
}

void slot_init(Task *task)
{
}

void slot_destroy(Task *task)
{
    release_task_id(task->id);
}

void slot_update(Task *task)
{
}
