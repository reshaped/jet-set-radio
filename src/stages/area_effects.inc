#include "player/player.h"
#include "stages/group.h"
#include "object/area_spawns.h"
#include "object/area_events.h"
#include "stages/stage_areas.h"

void SETUP_AREAS(Task *task, int area)
{
    SprayCanSpawn ***spray;
    AreaEvent **scripts;
    EnemySpawn ****groups;
    EnemyRegions ***regions;
    HealthSpawn ***health;
    GraffitiSpawn ***graffiti;
    regions = mission_enemy_regions();
    groups = mission_enemy_groups();
    scripts = stage_area_scripts();
    spray = mission_spray_spawns();
    health = mission_health_spawns();
    graffiti = mission_graffiti_spawns();
    set_spray_spawns(task, spray);
    set_health_spawns(task, health);
    set_graffiti_spawns(task, graffiti);
    init_area_objects(task, regions, groups, scripts, area);
    start_spray_area(task, area);
    start_health_area(task, area);
    start_graffiti_area(task, area);
}

#ifdef STOP_AREAS
void STOP_AREAS(Task *task)
{
    stop_spray_areas(task);
    stop_health_areas(task);
    stop_graffiti_areas(task);
    stop_area_objects(task);
}
#endif

void CLEAR_AREAS(Task *task)
{
    clear_spray_slots(task);
    clear_health_slots(task);
    clear_graffiti_slots(task);
    clear_area_objects(task);
}

void UPDATE_AREAS(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        update_area_objects(task, &player->position);
    }
}

/* USE_AREA names the area to start, then the three to stop. SWITCH_AREAS
 * applies them to the enemy waves and to each kind of pickup */
#define USE_AREA(a, b, c, d)                                                   \
    active = (a);                                                              \
    first = (b);                                                               \
    second = (c);                                                              \
    third = (d)
#define APPLY_AREAS(stop, start)                                               \
    stop(task, first);                                                         \
    stop(task, second);                                                        \
    stop(task, third);                                                         \
    start(task, active)
#define SWITCH_AREAS()                                                         \
    APPLY_AREAS(stop_object_area, start_object_area);                          \
    APPLY_AREAS(stop_spray_area, start_spray_area);                            \
    APPLY_AREAS(stop_health_area, start_health_area);                          \
    APPLY_AREAS(stop_graffiti_area, start_graffiti_area)
