#include "stages/view.h"
#include "task/stage.h"
#include "stages/resources.h"
#include "stages/stage_cells.h"
#include "stages/stage_time.h"
#include "stages/group.h"
#include "stages/object_models.h"
#include "collision/pool.h"
#include "object/area_events.h"
#include "object/area_slots.h"
#ifdef NONMATCHING
#include "scenery.h"
#endif

Vec3 stage_reference_point, stage_previous_reference, stage_reference_velocity;
float stage_reference_speed;
Vec3 stage_camera_position, stage_camera_direction;
Model **stage_object_models;
TextureList **stage_object_textures;
Model **stage_object_lod_models;
TextureList **stage_object_lod_textures;
CollisionModel **stage_object_collision;
Model **stage_object_alt_models;
float stage_object_lod_distance_squared;

int stage_area;
int stage_previous_area;
int stage_area_ticks;
int stage_area_elapsed[CAMERA_AREA_MAX];
int stage_elapsed;
int stage_area_timers[CAMERA_AREA_MAX];
int stage_timer, stage_timer_active;
void (*stage_timeout)(void);
void (*stage_area_timeout)(int);
int *stage_cell_areas;
int (*stage_lookup_area)(void);
void (*stage_area_callback)(int area, int previous);
int camera_target_enabled;
CellVisibility *stage_visibility;
int stage_cell, stage_previous_cell, stage_cell_count;
unsigned stage_area_cells[CAMERA_AREA_MAX];
int (*stage_lookup_cell)(void);
void (*stage_cell_callback)(int cell, int previous);
Hit **stage_cell_hits;
CellQuad **stage_quads;
void (*stage_quad_callback)(unsigned, int);
float stage_detail_scale;

int view_a_angle;
float view_a_offset;
Vec3 view_a_origin, view_a_edge_a, view_a_edge_b;
int view_b_angle;
float view_b_offset;
Vec3 view_b_origin, view_b_edge_a, view_b_edge_b;
int view_angle;
float view_offset;
Vec3 view_origin, view_edge_a, view_edge_b;

/* each range starts as a circle of radius 500, RANGE_OFFSET along the
 * camera's direction. RANGE_LIMIT is the radius squared */
#define RANGE_OFFSET 300
#define RANGE_LIMIT 250000

#pragma opt_dead_assignments off
void reset_stage_cells(void)
{
    Vec3 *point;
    int no_cell;

#ifdef NONMATCHING
    reset_scenery_bounds();
#endif
    stage_area = 0;
    stage_previous_area = PASSAGE;
    stage_area_ticks = 0;
    stage_area_elapsed[0] = 0;
    stage_area_timers[0] = 0;
    stage_area_elapsed[1] = 0;
    stage_area_timers[1] = 0;
    stage_area_elapsed[2] = 0;
    stage_area_timers[2] = 0;
    stage_area_elapsed[3] = 0;
    stage_area_timers[3] = 0;
    stage_area_elapsed[4] = 0;
    stage_area_timers[4] = 0;
    stage_area_elapsed[5] = 0;
    stage_area_timers[5] = 0;
    stage_elapsed = 0;
    stage_timer = 0;
    stage_timer_active = 0;
    area_events_area = 2;
    stage_lookup_area = lookup_stage_area;
    stage_lookup_cell = find_stage_player_cell;
    stage_area_callback = 0;
    stage_cell_callback = 0;
    stage_quad_callback = 0;
    area_event_callback = 0;
    stage_timeout = 0;
    stage_area_timeout = 0;
    stage_visibility = 0;
    stage_cell_hits = 0;
    stage_cell_count = 0;
    stage_area_cells[0] = 0;
    stage_area_cells[1] = 0;
    stage_area_cells[2] = 0;
    stage_area_cells[3] = 0;
    stage_area_cells[4] = 0;
    stage_area_cells[5] = 0;
    no_cell = -1;
    stage_cell = no_cell;
    stage_previous_cell = no_cell;
    camera_target_enabled = 0;
    stage_quads = 0;
    area_events = 0;
    stage_detail_scale = 1;
    view_angle = 0;
    view_b_angle = 0;
    view_a_angle = 0;
    view_offset = 0;
    view_b_offset = 0;
    view_a_offset = 0;
    range_c_offset = RANGE_OFFSET;
    stage_range_offset = RANGE_OFFSET;
    range_a_offset = RANGE_OFFSET;
    range_c_limit = RANGE_LIMIT;
    stage_distance_limit = RANGE_LIMIT;
    range_a_limit = RANGE_LIMIT;
    point = stage_spawn_position();
    stage_reference_point.x = point->x;
    stage_reference_point.y = point->y;
    stage_reference_point.z = point->z;
    stage_previous_reference.x = point->x;
    stage_previous_reference.y = point->y;
    stage_previous_reference.z = point->z;
    view_a_angle = 0;
    stage_backdrop_mode = 0;
    stage_object_models = 0;
    stage_object_textures = 0;
    stage_object_lod_models = 0;
    stage_object_lod_textures = 0;
    stage_object_collision = 0;
    stage_object_lod_distance_squared = 0;
}
