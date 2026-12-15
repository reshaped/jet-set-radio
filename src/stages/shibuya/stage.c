#include "player/player.h"
#include "object/mission_set.h"
#include "stages/resources.h"
#include "stages/shibuya/spawn.h"
#include "stages/stage_areas.h"
#include "stages/shibuya/district.h"
#include "task/attract_switch.h"

/* start_shibuya_stage gives the group task a zeroed buffer of this size.
 * nothing in Shibuya reads it, and destroy_shibuya_stage and
 * finish_shibuya_stage free it */
#define BUFFER_BYTES 4

/* nothing writes stage1_backdrop_a_texture, so layer A draws stage1_backdrop_a
 * under the texture list set last */
TextureList *stage1_backdrop_a_texture;

int shibuya_cell_area(int cell)
{
    return stage1_attract_data[cell];
}

#pragma opt_loop_invariants off
#pragma opt_common_subs off
void select_stage1_split_cells(unsigned mask)
{
    unsigned i;
    for (i = 0; i < STAGE1_SPLIT_CELL_COUNT; ++i) {
        if (mask & (1 << i)) {
            stage1_group3_cells[stage1_split_cells[i]] = stage1_split_b[i];
        } else {
            stage1_group3_cells[stage1_split_cells[i]] = stage1_split_a[i];
        }
    }
}
#pragma opt_loop_invariants on

void init_shibuya_stage(Task *task)
{
    njSetBackColor(0xff808080, 0xff808080, 0xff808080);
}

void destroy_shibuya_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;

    disable_cell_light();
    disable_cell_colors();
    clear_stage_triggers(task);
    clear_stage_targets(task);
    clear_stage1_areas(task);
    end_stage1_area_switch(task);
    clear_stage1_objects(task);
    free_stage1_collision(task);
    disable_stage_visibility();
    clear_effect_map();
    if (stage->buffer) {
        syFree(stage->buffer);
        stage->buffer = 0;
    }
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

#pragma opt_common_subs on
void start_shibuya_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int area, mask, time_limit, cell;
    StageObject ***objects;
    StageAreaCounts counts;

    stage1_sound_timer = 1;
    stage_object_state = 0;
    stage_object_model_a = stage1_object_model_a;
    stage_object_texture_a = stage1_object_texture_a;
    stage_object_motion_a = stage1_object_motion_a;
    stage_object_model_b = stage1_object_model_b;
    stage_object_texture_b = stage1_object_texture_b;
    stage_object_motion_b = stage1_object_motion_b;
    stage_object_model_c = stage1_object_model_c;
    stage_object_motion_c = stage1_object_motion_c;
    stage_object_model_d = stage1_object_model_d;
    stage_object_texture_d = stage1_object_texture_d;
    stage->unused_status = 0;
    stage->buffer = syMalloc(BUFFER_BYTES);
    clear_bytes(stage->buffer, BUFFER_BYTES);
    get_play_state();
    cell = stage_initial_cell();
    mask = stage_group_options();
    stage->npc_groups = mission_npc_groups();
    stage->cell_objects = mission_cell_objects();
    time_limit = stage_time_limit();
    area = stage1_attract_data[cell];
    objects = stage1_object_lists;
    select_stage1_split_cells(mask);
    reset_stage_cells();
    counts = stage1_area_cell_counts;
    init_stage_visibility(change_stage1_area, change_stage1_cell,
                          stage1_visibility, stage1_camera, STAGE1_CELL_COUNT,
                          counts.counts, cell);
    set_effect_map(stage1_volumes_map);
    if (time_limit) {
        set_stage_timer(stage_timer_ticks(time_limit));
        set_stage_timeout(stage1_timeout);
    }
    set_stage_quads(stage1_quad_callback, stage1_quads);
    set_view_a(0, 26.0F);
    set_view_b(0, 240.0F);
    set_stage_view(0, 350.0F);
    set_range_a(120.0F, 110.0F);
    set_stage_range(1200.0F, 800.0F);
    set_range_c(1750.0F, 1250.0F);
    set_stage_backdrop(stage1_backdrop_a, stage1_backdrop_b, 0,
                       stage1_backdrop_a_texture, stage1_backdrop_b_texture, 0,
                       0, BACKDROP_B_SPEED, 0);
    init_cell_light(0, 1.0F, 1.0F, 1.0F, -1.0F, -0.71F, -1.0F, 0.95F, 0.47F);
    init_cell_colors(&light_color, &light_dark_color, &light_source, 255, 255,
                     255, 138, 138, 170, -1.0F, -1.0F, -1.0F,
                     stage1_color_lights);
    init_stage_events(task, spawn_stage1_model);
    init_stage_targets(task, stage1_targets_complete, objects);
    init_stage1_areas(task, area);
    init_stage1_area_switch(task);
    init_stage1_factories(task);
    init_stage1_collision(task);
    change_stage1_objects(task, cell, -1);
    start_stage_targets(task);
    select_cell_colors(cell);
}

#pragma opt_common_subs off
void finish_shibuya_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;

    disable_cell_light();
    disable_cell_colors();
    delete_stage_triggers(task);
    stop_stage_targets(task);
    stop_stage1_areas(task);
    end_stage1_area_switch(task);
    delete_stage1_objects(task);
    free_stage1_collision(task);
    disable_stage_visibility();
    clear_effect_map();
    if (stage->buffer) {
        syFree(stage->buffer);
        stage->buffer = 0;
    }
}

int update_shibuya_stage(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);

    if (player) {
        set_stage_reference(&player->position);
        set_stage_velocity(&player->velocity, player->speed);
        set_camera_position(&player->position);
    }
    update_stage_cells();
    register_stage1_collision(task);
    update_stage_triggers(task);
    update_stage_targets(task);
    update_stage1_areas(task);
    register_stage_plane(&stage1_plane_0);
    register_stage_plane(&stage1_plane_1);
    register_stage_plane(&stage1_plane_2);
    register_stage_plane(&stage1_plane_3);
    update_stage1_regions(task);
    update_stage1_sound((StageGroupTask *)task);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    return STAGE_RUNNING;
}

void draw_shibuya_stage(Task *task)
{
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    draw_stage1_cells(task);
    draw_centered_backdrop();
}

void draw_child_shibuya_stage(Command *cmd)
{
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    draw_stage1_cells(((StageGroupChild *)cmd)->parent);
    draw_centered_backdrop();
}
