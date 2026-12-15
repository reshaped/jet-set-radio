#include "effect/player_effect_assets.h"
#include "stages/stage_parents.h"
#include "object/area_spawns.h"

void emit_stage_effect(Vec3 *position, int kind)
{
    int variant[4] = {0, 1, 0, 1};

    switch (kind) {
    case 0:
    case 1:
        emit_spray_can(position, variant[kind]);
        break;
    case 2:
    case 3:
        emit_health_pickup(position, variant[kind]);
        break;
    }
}

#define EFFECT_PARENT(name)                                                    \
    void name(Task *task)                                                      \
    {                                                                          \
        (void)task;                                                            \
    }

EFFECT_PARENT(update_event_enemies_parent)
EFFECT_PARENT(update_event_slots_parent)
EFFECT_PARENT(update_event_models_parent)
EFFECT_PARENT(update_cell_objects_parent)
EFFECT_PARENT(update_stage_effects_parent)
EFFECT_PARENT(update_spray_cans_parent)
EFFECT_PARENT(update_health_pickups_parent)
EFFECT_PARENT(update_graffiti_pickups_parent)
EFFECT_PARENT(update_targets_parent)
EFFECT_PARENT(update_event_objects_parent)
EFFECT_PARENT(update_selection_events_parent)
EFFECT_PARENT(update_stage_displays_parent)
