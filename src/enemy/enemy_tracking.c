#include "motion/aim.h"
#include "motion/angles.h"
#include "archives/enemy_cache.h"
#include "enemy/enemy_tracking.h"
#include "task/transition.h"
#include "task/draw.h"
#include "player/player.h"
#include "draw/chunk_light.h"
#include "camera/view_commands.h"

int enemy_last_impact_count, enemy_impact_count, enemy_last_impact_row;
float enemy_view_scale;
Vec3 enemy_player_history[PLAYER_HISTORY];
unsigned enemy_history_index;
int enemy_shadow_angle;
EnemyTrigger *enemy_triggers;
EnemyPoint enemy_points[ENEMY_POINT_LIMIT];
int enemy_point_count;
int enemy_controller;
int enemy_marker_animation_requested, enemy_marker_requested;
EnemyRegions *enemy_regions;

void add_enemy_point(Vec3 *position, int attribute)
{
    if (enemy_reset_points) {
        enemy_point_count = 0;
        enemy_reset_points = 0;
    }
#ifdef NONMATCHING
    if (enemy_point_count < 0 || enemy_point_count >= ENEMY_POINT_LIMIT) {
        return;
    }
#endif
    enemy_points[enemy_point_count].position = *position;
    enemy_points[enemy_point_count++].attribute = attribute;
}

EnemyPoint *get_enemy_points(int *count)
{
    *count = enemy_point_count;
    return enemy_points;
}

void init_enemy_tracking(Task *task)
{
    enemy_history_index = 0;
    enemy_marker_requested = 0;
    enemy_marker_animation_requested = 0;
    enemy_regions = 0;
    enemy_point_count = 0;
    enemy_impact_count = 0;
    enemy_last_impact_count = 0;
    enemy_last_impact_row = 0;
    enemy_view_scale = 1.0F;
}

void destroy_enemy_tracking(Task *task)
{
    release_list_textures(TEXTURE_RELEASE_ENEMIES);
}

void update_enemy_tracking(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    unsigned component;

    if (enemy_reset_points) {
        enemy_point_count = 0;
    }
    enemy_reset_points = 1;
    if (!player) {
        return;
    }

    if (++enemy_history_index >= PLAYER_HISTORY) {
        enemy_history_index = 0;
    }

    /* the store to enemy_player_history[enemy_history_index], spelled as an
     * offset of 3 * index floats */
    component = enemy_history_index * 2;
    component += enemy_history_index;
    *(Vec3 *)((char *)enemy_player_history + component * sizeof(float)) =
        player->effect_position;

    if (enemy_regions) {
        player_region = find_enemy_region(enemy_regions, &player->position);
    } else {
        player_region = -1;
    }

    if (enemy_marker_requested) {
        player->marker_visible = 1;
        enemy_marker_requested = 0;
    } else {
        player->marker_visible = 0;
    }
    if (enemy_marker_animation_requested) {
        player->marker_visible = 0;
        player->marker_animated = 1;
        enemy_marker_animation_requested = 0;
    } else {
        player->marker_animated = 0;
    }

    enemy_last_impact_count = enemy_impact_count;
    enemy_impact_count = 0;
    enemy_last_impact_row = 1 - enemy_last_impact_row;
}

void draw_enemy_tracking(Task *task)
{
    Angles angles;
    Player *player = (Player *)find_task(TASK_PLAYER);

    if (player) {
        aim_toward_vector(&angles, get_stage_light_direction(),
                          ANGLE_HALF_TURN);
        enemy_shadow_angle = angles.y;
        if (player->view_region) {
#ifdef NONMATCHING
            enemy_view_scale = current_camera.angle ? (float)VIEW_CHASE_FOV /
                                                          current_camera.angle
                                                    : 1.0F;
#else
            enemy_view_scale = (float)VIEW_CHASE_FOV / current_camera.angle;
#endif
        } else {
            enemy_view_scale = 1.0F;
        }
    }
}
