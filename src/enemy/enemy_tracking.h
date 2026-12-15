#ifndef JGR_ENEMY_TRACKING_H
#define JGR_ENEMY_TRACKING_H

#include "timing.h"
#include "motion/vec3.h"
#include "task/task.h"
#include "draw/material.h"

typedef struct {
    int index;
    Vec3 point;
} EnemyNeighbor;

/* the neighbors a search tries at each region */
#define NEIGHBORS_TRIED 3

typedef struct {
    Vec3 minimum, maximum;
    Vec3 center;
    unsigned count;
    EnemyNeighbor *neighbors;
} EnemyRegion;

typedef struct {
    int count;
    EnemyRegion *regions;
    float (*matrix)[4];
} EnemyRegions;

typedef struct {
    Vec3 position;
    int attribute;
} EnemyPoint;

typedef struct {
    Vec3 position;
    float radius;
    int count;
    void *entries;
} EnemyTrigger;

/* both point into the stage's data. set_enemy_triggers sets enemy_triggers,
 * and init_area_objects sets enemy_regions */
extern EnemyTrigger *enemy_triggers;
extern EnemyRegions *enemy_regions;

/* create the tracking task, unless one is alive, and an enemy sound task. every
 * bank becomes ENEMY_UNLOADED, with no references, and every resident slot
 * ENEMY_SLOT_EMPTY. enemy_lists and enemy_triggers become empty. every effect
 * id must be free, as reset_effect_ids never returns while one is taken */
void start_stage_enemies(void);
void init_enemy_tracking(Task *task);
void update_enemy_tracking(Task *task);
void draw_enemy_tracking(Task *task);
void destroy_enemy_tracking(Task *task);
/* init_area_objects calls it before it sets enemy_regions. it does nothing */
void prepare_enemy_regions(void);

#define ENEMY_POINT_LIMIT 10

/* add a point to this tick's list, which holds at most ENEMY_POINT_LIMIT. the
 * original doesn't check. a tick's first call empties the last tick's list */
void add_enemy_point(Vec3 *position, int attribute);
/* return the list add_enemy_point fills, with its length in *count */
EnemyPoint *get_enemy_points(int *count);

/* return the index of the first region of map that holds position, or -1. a
 * null map holds none. map->matrix, when set, first takes position into the
 * regions' space */
int find_enemy_region(EnemyRegions *map, Vec3 *position);

enum { PLAYER_HISTORY = GAME_TICKS_PER_SECOND };

/* the length of a row of enemy_impact_points. the original doesn't test for a
 * ninth impact in a tick */
#define ENEMY_IMPACT_LIMIT 8

/* the index of enemy_player_history's newest entry */
extern unsigned enemy_history_index;
/* two rows of impact positions, one a tick. register_enemy_impact appends to
 * one row while chain nodes read the other */
extern Vec3 enemy_impact_points[2][ENEMY_IMPACT_LIMIT];

/* a ring of the skater's effect_position, one entry a tick, over the last
 * second */
extern Vec3 enemy_player_history[PLAYER_HISTORY];
extern int enemy_controller;
/* this tick's impacts go to row 1 - enemy_last_impact_row, and
 * enemy_impact_count counts them. row enemy_last_impact_row holds the last
 * tick's, and enemy_last_impact_count counts those */
extern int enemy_impact_count;
extern int enemy_last_impact_row;
extern int enemy_last_impact_count;
/* enemy_marker_requested shows the skater's marker for a tick, and
 * enemy_marker_animation_requested animates it instead. update_enemy_tracking
 * passes each to the skater and clears it */
extern int enemy_marker_requested;
extern int enemy_marker_animation_requested;
/* the yaw of the stage's light direction, which draw_enemy_tracking sets */
extern int enemy_shadow_angle;
/* VIEW_CHASE_FOV over the camera's angle while the skater has a view_region,
 * else 1 */
extern float enemy_view_scale;

extern NinjaMaterial enemy_fade_material, enemy_detail_fade_material;

#endif
