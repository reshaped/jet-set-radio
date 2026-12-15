#include "timing.h"
#include "stages/place56.h"
#include "player/player.h"
#include "object/mission_set.h"
#include "stages/lights.h"
#include "stages/resources.h"
#include "stages/draw.h"
#include "stages/stage_areas.h"

TextureList *stage6_backdrop_texture_b, *stage6_backdrop_texture_a;

void bind_stage6_objects(void);
void change_stage6_cell(int cell, int previous);
void change_stage6_area(int area, int previous);

int grind_square_cell_area(int cell)
{
    return stage6_attract_data[cell];
}

void init_grind_square_stage(Task *task)
{
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

void destroy_grind_square_stage(Task *task)
{
    clear_stage_triggers(task);
    clear_stage6_areas(task);
    clear_stage6_objects(task);
    clear_stage6_object_state();
    clear_stage_targets(task);
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    disable_stage_visibility();
}

void start_grind_square_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int area, cell, limit;

    bind_stage6_objects();
    get_play_state();
    cell = stage_initial_cell();
    stage->npc_groups = mission_npc_groups();
    stage->cell_objects = mission_cell_objects();
    limit = stage_time_limit();
    area = stage6_attract_data[cell];
    reset_stage_cells();
    init_stage_visibility(change_stage6_area, change_stage6_cell,
                          stage6_visibility, stage6_camera, STAGE6_CELL_COUNT,
                          stage6_area_cell_counts.counts, cell);
    if (limit) {
        set_stage_timer(stage_timer_ticks(limit));
    }
    set_view_a(0, 30.0F);
    set_view_b(0, 240.0F);
    set_stage_view(0, 350.0F);
    set_range_a(200.0F, 150.0F);
    set_stage_range(1000.0F, 650.0F);
    set_range_c(2000.0F, 1500.0F);
    set_stage_backdrop_mode(0);
    init_stage6_objects(task);
    init_stage_targets(task, 0, stage6_object_lists);
    start_stage_targets(task);
    set_stage_backdrop(stage6_backdrop_a, stage6_backdrop_alt,
                       stage6_backdrop_b, stage6_backdrop_texture_a,
                       stage6_backdrop_texture_b, stage6_texture_d, 0,
                       BACKDROP_B_SPEED, 0);
    init_stage_events(task, spawn_stage6_model);
    change_stage6_objects(task, cell, -1);
    init_stage6_areas(task, area);
    init_cell_light(stage6_lights, 1.0F, 0.79F, 0.52F, -0.47F, -0.27F, 1.0F,
                    0.65F, 0.2F);
    init_cell_colors(&light_color, &light_dark_color, &light_source, 215, 201,
                     227, 0, 0, 0, -0.49F, -1.0F, 0.41F, stage6_color_lights);
    select_cell_light(cell);
    select_cell_colors(cell);
    init_stage6_object_state();
}

void finish_grind_square_stage(Task *task)
{
    clear_stage6_areas(task);
    disable_cell_light();
    disable_cell_colors();
    clear_stage6_object_state();
    delete_stage_triggers(task);
}

int update_grind_square_stage(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        set_stage_reference(&player->position);
        set_stage_velocity(&player->velocity, player->speed);
    }
    if (stage6_special_collision) {
        register_special(stage6_special_collision, TASK_STAGE);
    }
    update_stage_cells();
    update_stage_triggers(task);
    update_stage_targets(task);
    update_stage6_areas(task);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    return STAGE_RUNNING;
}

void draw_grind_square_stage(Task *task)
{
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    if (queue_busy) {
        draw_all_stage6_cells(task);
    } else {
        draw_stage6_cells(task);
    }
    draw_stage_backdrop();
}

void draw_child_grind_square_stage(Command *cmd)
{
    step_cell_lighting();
    apply_cell_lighting();
    update_stage_view(&current_camera);
    draw_stage6_cells(((StageGroupChild *)cmd)->parent);
    draw_stage_backdrop();
}

void bind_stage6_objects(void)
{
    stage_object_state = 0;
    stage_object_model_a = stage6_object_a;
    stage_object_texture_a = stage6_texture_a;
    stage_object_motion_a = stage6_motion_a;
    stage_object_model_b = stage6_object_b;
    stage_object_texture_b = stage6_texture_b;
    /* stage6_object_b_alt is the same model as stage6_object_b. nothing reads
     * stage_object_motion_b */
    stage_object_motion_b = (Motion *)stage6_object_b_alt;
    stage_object_model_c = stage6_object_c;
    stage_object_motion_c = stage6_motion_c;
    stage_object_model_d = stage6_object_d;
    stage_object_texture_d = stage6_texture_c;
}

void change_stage6_cell(int cell, int previous)
{
    change_stage6_objects(find_task(TASK_STAGE), cell, previous);
    fade_to_cell_light(cell, GAME_TICKS_PER_SECOND);
    fade_to_cell_colors(cell, GAME_TICKS_PER_SECOND);
}

void change_stage6_area(int area, int previous)
{
    (void)area;
    find_task(TASK_STAGE);
}
