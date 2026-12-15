#include "player/player.h"
#include "object/mission_set.h"
#include "stages/resources.h"
#include "stages/benten/district.h"
#include "stages/benten/overrides.h"
#include "object/area_spawns.h"
#include "object/area_events.h"
#include "stages/stage_areas.h"
#include "sound/ambient_sound.h"

/* start_benten_stage gives the group task a buffer of this size. nothing
 * reads the buffer, and destroy_benten_stage frees it */
#define BUFFER_BYTES 188

int benten_cell_area(int cell)
{
    return stage3_attract_data[cell];
}

void init_benten_stage(Task *task)
{
    (void)task;
}

/* common subexpression elimination is off from destroy_benten_stage to the
 * file's end */
#pragma opt_common_subs off
void destroy_benten_stage(Task *task)
{
    StageGroupTask *group = (StageGroupTask *)task;

    remove_stage3_overrides(task);
    disable_cell_light();
    disable_cell_colors();
    clear_stage_triggers(task);
    clear_stage_targets(task);
    clear_stage3_areas(task);
    finish_stage3_attract(task);
    free_stage3_collision(task);
    clear_stage3_objects(task);
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    disable_stage_visibility();
    if (group->buffer) {
        syFree(group->buffer);
        group->buffer = 0;
    }
}

void start_benten_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int mask, time_limit;
    SprayCanSpawn ***spray;
    int area, cell;
    StageAreaCounts counts;
    TextureList *texture;

    stage->buffer = syMalloc(BUFFER_BYTES);
    clear_bytes(stage->buffer, BUFFER_BYTES);
    stage_object_state = 0;
    stage_object_model_a = stage3_object_model_a;
    stage_object_texture_a = stage3_object_texture_a;
    stage_object_motion_a = stage3_object_motion_a;
    stage_object_model_b = stage3_object_model_b;
    stage_object_texture_b = stage3_object_texture_b;
    stage_object_motion_b = stage3_object_motion_b;
    stage_object_model_c = stage3_object_model_c;
    stage_object_motion_c = stage3_object_motion_c;
    stage_object_model_d = stage3_object_model_d;
    stage_object_texture_d = stage3_object_texture_d;
    get_play_state();
    mission_enemy_regions();
    mission_enemy_groups();
    stage_area_scripts();
    spray = mission_spray_spawns();
    cell = stage_initial_cell();
    mask = stage_group_options();
    stage->npc_groups = mission_npc_groups();
    stage->cell_objects = mission_cell_objects();
    time_limit = stage_time_limit();
    area = stage3_attract_data[cell];
    reset_stage_cells();
    init_stage3_overrides(task);
    apply_stage3_overrides(mask);
    counts = stage3_area_cell_counts;
    init_stage_visibility(change_stage3_area, change_stage3_cell,
                          stage3_visibility, stage3_camera, STAGE3_CELL_COUNT,
                          counts.counts, cell);
    if (time_limit) {
        set_stage_timer(stage_timer_ticks(time_limit));
        set_stage_timeout(stage3_timeout);
    }
    set_stage_quads(stage3_quad_callback, stage3_quads);
    set_view_a(0, 32.0F);
    set_view_b(0, 85.0F);
    set_stage_view(0, 200.0F);
    set_range_a(600.0F, 400.0F);
    set_stage_range(1000.0F, 650.0F);
    set_range_c(2000.0F, 1500.0F);
    set_stage_backdrop_mode(0);
    init_stage3_collision(task);
    init_stage3_objects(task);
    init_stage3_attract(task);
    init_stage_targets(task, stage3_targets_complete, stage3_object_lists);
    texture = stage3_backdrop_texture;
    set_stage_backdrop(stage3_backdrop_a, 0, stage3_backdrop_c, texture, 0,
                       texture, 0, BACKDROP_B_SPEED, 0);
    init_stage_events(task, spawn_stage3_model);
    set_spray_spawns(task, spray);
    init_stage3_lighting();
    change_stage3_objects(task, cell, -1);
    init_stage3_areas(task, area);
    init_cell_light(stage3_lights, 1.0F, 0.8F, 0.5F, -1.0F, -0.7F, 1.0F, 1.0F,
                    0.3F);
    init_cell_colors(&light_color, &light_dark_color, &light_source, 217, 195,
                     133, 70, 40, 0, -0.5F, -1.0F, 0.5F, stage3_color_lights);
    start_stage_targets(task);
    njSetBackColor(0xff000014, 0xff000014, 0xff000014);
    set_effect_map(stage3_volumes_map);
    spawn_persistent_stage3_props(task);
    select_cell_light(cell);
    select_cell_colors(cell);
    init_ambient_timer();
}

int update_benten_stage(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);

    if (player) {
        set_stage_reference(&player->position);
        set_stage_velocity(&player->velocity, player->speed);
    }
    update_stage_cells();
    register_stage3_overrides(task);
    register_stage3_collision(task);
    update_stage_triggers(task);
    update_stage_targets(task);
    update_stage3_areas(task);
    update_ambient_sound(task);
    update_stage3_lower_trains(task);
    register_stage3_planes();
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    return STAGE_RUNNING;
}

void draw_benten_stage(Task *task)
{
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    draw_stage3_cells(task);
    draw_stage_backdrop();
}

void draw_child_benten_stage(Command *cmd)
{
    step_cell_lighting();
    apply_cell_lighting();
    update_stage_view(&current_camera);
    draw_stage3_cells(((StageGroupChild *)cmd)->parent);
    draw_centered_backdrop();
}

void finish_benten_stage(Task *task)
{
    disable_stage_visibility();
    remove_stage3_overrides(task);
    disable_cell_light();
    disable_cell_colors();
    clear_effect_map();
    reset_ambient_timer();
    stop_stage3_areas(task);
    delete_stage_triggers(task);
    stop_stage_targets(task);
    finish_stage3_attract(task);
    free_stage3_collision(task);
    delete_stage3_objects(task);
}
