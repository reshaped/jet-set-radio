#include "object/area_pickup.h"
#define EFFECT_ID TASK_HEALTH_PICKUPS
#include "object/area_spawn_call.h"

void emit_health_pickup(Vec3 *position, int variant)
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
            /* the pickup keeps &spawn, which dies when this returns. being
             * temporary, it never writes through it */
            spawn.position = *position;
            spawn.variant = variant;
            id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            if (id >= 0) {
                START_TASK_WITH_ARG(effect_slot(effects, offset),
                                    (TaskCallback)update_item_pickup,
                                    (TaskCallback)draw_item_pickup,
                                    (TaskInit)init_temporary_item,
                                    (TaskCallback)destroy_item_pickup,
                                    sizeof(AreaPickup), id,
                                    TASK_LOCAL_ARG(spawn), 0);
            }
        }
    }
}
