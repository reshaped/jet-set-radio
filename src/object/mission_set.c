#include "object/mission_set.h"

int current_mission_index;

int select_mission_set(int index)
{
    MissionSet *entry = MISSION_SET_BASE;
    int i = 0;
    do {
        if (i == index) {
            current_mission_set = entry;
            current_mission_index = index;
            return 1;
        }
        entry = entry->next;
        ++i;
    } while (entry);
    return 0;
}

EnemyRegions ***mission_enemy_regions(void)
{
    return current_mission_set->regions;
}

EnemySpawn ****mission_enemy_groups(void)
{
    return current_mission_set->groups;
}

#define MISSION_TABLE(type, name, field)                                       \
    type mission_##name(void)                                                  \
    {                                                                          \
        return current_mission_set->field;                                     \
    }

MISSION_TABLE(EnemySpawn **, enemy_spawn_table, spawns)
MISSION_TABLE(struct StageObject **, enemy_target_table, enemy_targets)
MISSION_TABLE(EnemyTrigger **, enemy_trigger_table, triggers)
MISSION_TABLE(struct RouteGuideData **, selection_table, selections)
MISSION_TABLE(struct EnemyEffectScene ***, selection_effect_table,
              selection_effects)
MISSION_TABLE(void **, npc_groups, npc_groups)
MISSION_TABLE(void **, slot_table, slots)
MISSION_TABLE(StageObjectPlacement ***, cell_objects, cell_objects)

SprayCanSpawn ***mission_spray_spawns(void)
{
    return current_mission_set->spray_spawns;
}

HealthSpawn ***mission_health_spawns(void)
{
    return current_mission_set->health_spawns;
}

GraffitiSpawn ***mission_graffiti_spawns(void)
{
    return current_mission_set->graffiti_spawns;
}

MISSION_TABLE(void **, event_data_table, event_data)
MISSION_TABLE(struct TriggerStep **, player_events, player_events)
