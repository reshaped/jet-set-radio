#include "task/task.h"
#include "draw/material.h"
#include "enemy/enemy_tracking.h"
#include "enemy/enemy_group.h"

/* set_enemy_fade writes enemy_fade_material's alpha and makes it the
 * constant material, as set_enemy_detail_fade does with
 * enemy_detail_fade_material. nothing reads enemy_fade_reserved or
 * enemy_fade_reserved_alt */
#pragma aligndata8(enemy_fade_reserved)
NinjaMaterial enemy_fade_reserved[2] = {0};
NinjaMaterial enemy_fade_material = {0, 0, 0, 0};
NinjaMaterial enemy_fade_reserved_alt = {0, 0, 0, 0};
NinjaMaterial enemy_detail_fade_material = {0, 0, 0, 0};

EnemyPathTest enemy_path_tests[ENEMY_PATH_TESTS] = {
    path_test_world_area,       path_test_facing_cone,
    path_test_segment_crossing, path_test_directed_crossing,
    path_test_radius_xz,        path_test_local_area};
