#ifndef JGR_AREA_SPAWNS_H
#define JGR_AREA_SPAWNS_H

#include "stages/stage_parents.h"
#include "motion/vec3.h"

typedef struct {
    Vec3 position;
    int variant;
} SprayCanSpawn;

typedef struct {
    Vec3 position;
    int variant, disabled;
} HealthSpawn;

typedef struct {
    Vec3 position;
    int variant;
    int index; /* the design's index in game_settings.graffiti */
    int disabled;
} GraffitiSpawn;

/* each kind's pickups, in the slots of area_effects.h. no call reads its
 * Task argument.
 *
 * set_kind_spawns takes the mission's lists. lists[area] holds the area's
 * spawns up to a null one, and lists or any list may be null. collecting a
 * health or graffiti pickup disables its spawn, so those lists must be
 * writable. the call clears every area's request and ends a suspension.
 * set_health_spawns enables every spawn, and set_graffiti_spawns disables
 * each whose design game_settings has unlocked.
 *
 * start_kind_area requests area and starts its slot. stop_kind_area drops
 * the request and deletes the slot, and stop_kind_areas does so for every
 * area. release_kind_slots deletes every slot and suspends the kind. while
 * the kind is suspended, no call starts or deletes a slot.
 * restore_kind_slots ends the suspension, and starts the slot of each
 * requested area.
 * clear_kind_slots forgets the slots without deleting them */
#define DECLARE_PICKUPS(kind, type)                                            \
    void set_##kind##_spawns(Task *, type ***);                                \
    void stop_##kind##_areas(Task *);                                          \
    void clear_##kind##_slots(Task *);                                         \
    void start_##kind##_area(Task *, unsigned);                                \
    void stop_##kind##_area(Task *, unsigned);                                 \
    void release_##kind##_slots(void);                                         \
    void restore_##kind##_slots(void)

DECLARE_PICKUPS(spray, SprayCanSpawn);
DECLARE_PICKUPS(health, HealthSpawn);
DECLARE_PICKUPS(graffiti, GraffitiSpawn);
#undef DECLARE_PICKUPS

/* has_collected_spray_can returns 1 once record_spray_can_pickup has run
 * since set_spray_spawns, else 0 */
void record_spray_can_pickup(void);
int has_collected_spray_can(void);
/* drop a pickup of variant at position under the current area's slot.
 * nothing drops in the passage or in an area without a slot. a dropped spray
 * can is deleted once collected, where a placed one comes back */
void emit_spray_can(Vec3 *position, int variant);
void emit_health_pickup(Vec3 *position, int variant);

/* the current mission set's lists for set_kind_spawns */
SprayCanSpawn ***mission_spray_spawns(void);
HealthSpawn ***mission_health_spawns(void);
GraffitiSpawn ***mission_graffiti_spawns(void);

#endif
