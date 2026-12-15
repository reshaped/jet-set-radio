#include "object/area_pickup.h"
#define EFFECT_ID TASK_SPRAY_CANS
#include "object/area_spawn_call.h"

void emit_spray_can(Vec3 *position, int variant)
{
    unsigned area = get_stage_area();
    EffectParent *effects;
    EffectSpawn spawn;
    int id;

    if (area < PASSAGE) {
        effects = (EffectParent *)find_task(EFFECT_ID);
        if (effects) {
            unsigned offset = area * sizeof(Task *);
            if (!effect_slot(effects, offset)) {
                return;
            }
            spawn.position = *position;
            spawn.variant = variant;
            id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            if (id >= 0) {
                START_TASK_WITH_ARG(effect_slot(effects, offset),
                                    (TaskCallback)update_spray_can,
                                    (TaskCallback)draw_spray_can,
                                    (TaskInit)init_transient_spray_can,
                                    (TaskCallback)destroy_spray_can,
                                    sizeof(SprayCan), id, TASK_LOCAL_ARG(spawn),
                                    0);
            }
        }
    }
}
