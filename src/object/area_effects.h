#ifndef JGR_AREA_EFFECTS_H
#define JGR_AREA_EFFECTS_H

#include "object/area_spawns.h"
#include "object/area_slots.h"

/* one kind of pickup's state and slot calls. the includer defines EFFECT_ID
 * as TASK_SPRAY_CANS, TASK_HEALTH_PICKUPS or TASK_GRAFFITI_PICKUPS. each
 * name below then stands for the kind's own, so that for spray cans,
 * requested is area_spray_requested */
#if EFFECT_ID == TASK_SPRAY_CANS
typedef SprayCanSpawn EffectSpawn;
#define PICKUP_NAME(verb, noun) verb##_spray_##noun
#elif EFFECT_ID == TASK_HEALTH_PICKUPS
typedef HealthSpawn EffectSpawn;
#define PICKUP_NAME(verb, noun) verb##_health_##noun
#elif EFFECT_ID == TASK_GRAFFITI_PICKUPS
typedef GraffitiSpawn EffectSpawn;
#define PICKUP_NAME(verb, noun) verb##_graffiti_##noun
#endif

/* the task with ID EFFECT_ID. slots[area] is the task that parents the
 * area's live pickups, or null */
typedef struct {
    Task task;
    Task *slots[AREA_COUNT];
} EffectParent;

#define requested PICKUP_NAME(area, requested)
#define suspended PICKUP_NAME(area, suspended)
#define spawns PICKUP_NAME(area, spawns)
#define stop_area PICKUP_NAME(stop, area)
#define start_slot PICKUP_NAME(start, slot)
#define stop_slot PICKUP_NAME(stop, slot)
#define slot_init PICKUP_NAME(init, slot)
#define slot_destroy PICKUP_NAME(destroy, slot)
#define slot_update PICKUP_NAME(update, slot)

/* requested[area] is set from the area's start to its stop, whether or not
 * the slots are suspended. spawns[area] lists the area's spawns up to a null
 * one. spawns, or any list, may be null */
extern int requested[AREA_COUNT];
extern int suspended;
extern EffectSpawn ***spawns;

/* start_slot gives area a slot, unless it has one, with a pickup for each
 * spawn that isn't disabled. stop_slot deletes the slot and its pickups.
 * neither acts on the passage or while the slots are suspended. stop_area
 * also clears the area's request. parent goes unread */
void start_slot(Task *parent, unsigned area);
void stop_slot(Task *parent, unsigned area);
void stop_area(Task *parent, unsigned area);

/* the graffiti collected since set_graffiti_spawns. nothing reads it */
extern int stage_graffiti_count;

#endif
