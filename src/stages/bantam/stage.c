#include "timing.h"
#include "stages/place56.h"
#include "player/player.h"
#include "object/mission_set.h"
#include "stages/lights.h"
#include "stages/resources.h"
#include "stages/draw.h"
#include "stages/bantam/overrides.h"
#include "object/area_events.h"
#include "stages/stage_areas.h"

/* nothing assigns these two, so both stay null. stage5_backdrop_alt is
 * set_stage_backdrop's layer A model, so layer A draws nothing. layer C draws
 * stage5_backdrop with no texture list of its own, under whichever list was
 * set last */
TextureList *stage5_backdrop_texture;
Model *stage5_backdrop_alt;

void bind_stage5_objects(void);
void change_stage5_cell(int cell, int previous);
void change_stage5_area(int area, int previous);

int bantam_cell_area(int cell)
{
    return stage5_attract_data[cell];
}

void init_bantam_stage(Task *task)
{
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

void destroy_bantam_stage(Task *task)
{
    remove_stage5_overrides(task);
    clear_stage_triggers(task);
    clear_stage5_areas(task);
    clear_stage5_objects(task);
    disable_cell_light();
    disable_cell_colors();
    clear_stage5_object_state();
    clear_stage_targets(task);
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    disable_stage_visibility();
}

void start_bantam_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int area, cell, time_limit, mask;

    bind_stage5_objects();
    get_play_state();
    cell = stage_initial_cell();
    stage->npc_groups = mission_npc_groups();
    stage->cell_objects = mission_cell_objects();
    time_limit = stage_time_limit();
    mask = stage_group_options();
    area = stage5_attract_data[cell];
    reset_stage_cells();
    init_stage5_overrides(task);
    apply_stage5_overrides(mask);
    init_stage_visibility(change_stage5_area, change_stage5_cell,
                          stage5_visibility, stage5_camera, STAGE5_CELL_COUNT,
                          stage5_area_cell_counts.counts, cell);
    if (time_limit) {
        set_stage_timer(stage_timer_ticks(time_limit));
    }
    set_view_a(0, 30.0F);
    set_view_b(0, 240.0F);
    set_stage_view(0, 350.0F);
    set_range_a(200.0F, 150.0F);
    set_stage_range(1000.0F, 650.0F);
    set_range_c(2000.0F, 1500.0F);
    set_stage_backdrop_mode(0);
    init_stage5_objects(task);
    init_stage_targets(task, 0, stage5_object_lists);
    start_stage_targets(task);
    set_stage_backdrop(stage5_backdrop_alt, 0, stage5_backdrop,
                       stage5_backdrop_texture, 0, stage5_backdrop_texture, 0,
                       BACKDROP_B_SPEED, 0);
    init_stage_events(task, spawn_stage5_model);
    change_stage5_objects(task, cell, -1);
    init_stage5_areas(task, area);
    init_cell_light(stage5_lights, 1.0F, 1.0F, 1.0F, 0.5F, -1.0F, -1.0F, 0.9F,
                    0.4F);
    init_cell_colors(&light_color, &light_dark_color, &light_source, 255, 255,
                     255, 138, 138, 138, 0.5F, -1.0F, -1.0F,
                     stage5_color_lights);
    select_cell_light(cell);
    select_cell_colors(cell);
    init_stage5_object_state();
}

void finish_bantam_stage(Task *task)
{
    clear_stage5_areas(task);
    remove_stage5_overrides(task);
    disable_cell_light();
    disable_cell_colors();
    clear_stage5_object_state();
    delete_stage_triggers(task);
}

int update_bantam_stage(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        set_stage_reference(&player->position);
        set_stage_velocity(&player->velocity, player->speed);
    }
    update_stage_cells();
    if (stage5_special_collision) {
        register_special(stage5_special_collision, TASK_STAGE);
    }
    register_stage5_overrides(task);
    update_stage_triggers(task);
    update_stage_targets(task);
    update_stage5_areas(task);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    return STAGE_RUNNING;
}

void draw_bantam_stage(Task *task)
{
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    draw_stage5_cells(task);
    draw_centered_backdrop();
}

void draw_child_bantam_stage(Command *cmd)
{
    step_cell_lighting();
    apply_cell_lighting();
    update_stage_view(&current_camera);
    draw_stage5_cells(((StageGroupChild *)cmd)->parent);
    draw_centered_backdrop();
}

void bind_stage5_objects(void)
{
    stage_object_state = 0;
    stage_object_model_a = stage5_object_a;
    stage_object_texture_a = stage5_texture_a;
    stage_object_motion_a = stage5_motion_a;
    stage_object_model_b = stage5_object_b;
    stage_object_texture_b = stage5_texture_b;
    stage_object_motion_b = stage5_motion_b;
    stage_object_model_c = stage5_object_c;
    stage_object_motion_c = stage5_motion_c;
    stage_object_model_d = stage5_object_d;
    stage_object_texture_d = stage5_texture_d;
}

void change_stage5_cell(int cell, int previous)
{
    change_stage5_objects(find_task(TASK_STAGE), cell, previous);
    fade_to_cell_light(cell, GAME_TICKS_PER_SECOND);
    fade_to_cell_colors(cell, GAME_TICKS_PER_SECOND);
}

void change_stage5_area(int area, int previous)
{
    area_change_below_passage(find_task(TASK_STAGE), area);
}
