#include "object/area_effects.h"

#if EFFECT_ID == TASK_SPRAY_CANS
int spray_can_collected;
#endif
/* each kind defines these two in its own bss order */
#if EFFECT_ID == TASK_GRAFFITI_PICKUPS
int requested[AREA_COUNT];
int suspended;
#else
int suspended;
int requested[AREA_COUNT];
#endif
EffectSpawn ***spawns;

#if EFFECT_ID == TASK_SPRAY_CANS
void record_spray_can_pickup(void)
{
    spray_can_collected = 1;
}

int has_collected_spray_can(void)
{
    return spray_can_collected;
}
#endif

#if EFFECT_ID != TASK_GRAFFITI_PICKUPS
void PICKUP_NAME(set, spawns)(Task *parent, EffectSpawn ***lists)
{
    unsigned i;
    spawns = lists;
#if EFFECT_ID == TASK_SPRAY_CANS
    spray_can_collected = 0;
#else
    if (lists) {
        for (i = 0; i < AREA_COUNT; ++i) {
            EffectSpawn **list = spawns[i];
            if (list) {
                EffectSpawn *spawn;
                while ((spawn = *list) != 0) {
                    spawn->disabled = 0;
                    ++list;
                }
            }
        }
    }
#endif
    for (i = 0; i < AREA_COUNT; ++i) {
        requested[i] = 0;
    }
    suspended = 0;
}
#endif

void PICKUP_NAME(stop, areas)(Task *parent)
{
    unsigned i;
    for (i = 0; i < AREA_COUNT; ++i) {
        stop_area(parent, i);
    }
}

void PICKUP_NAME(clear, slots)(Task *parent)
{
    EffectParent *effects = (EffectParent *)find_task(EFFECT_ID);
    if (effects) {
        effects->slots[0] = 0;
        effects->slots[1] = 0;
        effects->slots[2] = 0;
        effects->slots[3] = 0;
        effects->slots[4] = 0;
        effects->slots[5] = 0;
    }
}
