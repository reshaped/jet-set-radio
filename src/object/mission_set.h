#ifndef JGR_MISSION_SET_H
#define JGR_MISSION_SET_H

#include "archives/buffers.h"
#include "stages/placements.h"
#include "object/area_spawns.h"
#include "object/area_events.h"

/* one mission's tables: a record of the MISSIONSET member loaded at
 * MISSION_SET_BUFFER. the records chain through next, which a null ends */
typedef struct MissionSet MissionSet;
struct MissionSet {
    int header[4];
    EnemyRegions ***regions;
    EnemySpawn ****groups;
    EnemySpawn **spawns;
    struct StageObject **enemy_targets;
    EnemyTrigger **triggers;
    struct RouteGuideData **selections;
    struct EnemyEffectScene ***selection_effects;
    void **npc_groups;
    void **slots;
    StageObjectPlacement ***cell_objects;
    SprayCanSpawn ***spray_spawns;
    HealthSpawn ***health_spawns;
    GraffitiSpawn ***graffiti_spawns;
    void **event_data;
    struct TriggerStep **player_events;
    int reserved;
    MissionSet *next;
};

#define MISSION_SET_BASE ((MissionSet *)MISSION_SET_BUFFER)
/* select_mission_set's record and its index. the record starts as the
 * first */
extern MissionSet *current_mission_set;
extern int current_mission_index;

/* select record number index, counting from 0 along next, and return 1.
 * return 0 when the chain is shorter, and leave the selection as it was */
int select_mission_set(int index);

/* the selected record's tables. a later selection replaces them */
EnemySpawn **mission_enemy_spawn_table(void);
struct StageObject **mission_enemy_target_table(void);
EnemyTrigger **mission_enemy_trigger_table(void);
struct RouteGuideData **mission_selection_table(void);
struct EnemyEffectScene ***mission_selection_effect_table(void);
void **mission_npc_groups(void);
void **mission_slot_table(void);
StageObjectPlacement ***mission_cell_objects(void);
void **mission_event_data_table(void);
struct TriggerStep **mission_player_events(void);

#endif
