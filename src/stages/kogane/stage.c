#include "timing.h"
#include "stages/collision.h"
#include "player/player.h"
#include "object/mission_set.h"
#include "stages/stage_time.h"
#include "stages/lights.h"
#include "event/attract.h"
#include "object/area_effect.h"
#include "stages/resources.h"
#include "stages/kogane/district.h"
#include "stages/kogane/volumes.h"
#include "stages/kogane/spawn.h"
#include "stages/draw.h"
#include "task/stage.h"
#include "sound/playback.h"
#include "stages/stage_areas.h"
#include "task/attract_switch.h"
#include "stages/kogane/displays.h"
#include "stages/kogane/cells.h"

#define BACK_COLOR 0xff783410

/* update_stage2_sound plays while the camera is within 500 units of
 * stage2_sound_position */
#define SOUND_DISTANCE_SQ 250000.0F

/* nothing sets stage2_backdrop_a_texture, so the backdrop's first layer draws
 * with whichever texture list was set last */
TextureList *stage2_backdrop_a_texture;

void update_stage2_sound(StageGroupTask *);
void update_stage2_volumes(void);
void stage2_update_hook(void);
void change_stage2_area(int area, int previous);
void change_stage2_cell(int cell, int old);
void update_stage2_backdrop(int cell);
void update_stage2_ranges(int cell);
void update_stage2_color(int cell);
void stage2_quad_callback(unsigned index, int result);
void stage2_targets_complete(Task *);
void stage2_timeout(void);

int kogane_cell_area(int cell)
{
    return stage2_attract_data[cell];
}

void select_stage2_cells(unsigned mask)
{
    unsigned i;
    for (i = 0; i < STAGE2_SPLIT_CELL_COUNT; ++i) {
        if (mask & (1U << i)) {
            stage2_group2_cells[stage2_split_cells[i]] =
                stage2_split_group2_b[i];
            stage2_group3_cells[stage2_split_cells[i]] =
                stage2_split_group3_b[i];
        } else {
            stage2_group2_cells[stage2_split_cells[i]] =
                stage2_split_group2_a[i];
            stage2_group3_cells[stage2_split_cells[i]] =
                stage2_split_group3_a[i];
        }
    }
}

void init_kogane_stage(Task *task)
{
    (void)task;
    njSetBackColor(BACK_COLOR, BACK_COLOR, BACK_COLOR);
}

#pragma opt_common_subs off
void destroy_kogane_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    disable_cell_light();
    disable_cell_colors();
    clear_stage_triggers(task);
    clear_stage_targets(task);
    clear_stage2_areas(task);
    end_stage2_area_switch(task);
    clear_stage2_objects(task);
    free_stage2_collision(task);
    clear_stage2_displays(task);
    disable_stage_visibility();
    clear_effect_map();
    if (stage->buffer) {
        syFree(stage->buffer);
        stage->buffer = 0;
    }
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

void start_kogane_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int area, mask;
    unsigned limit;
    int cell;
    StageObject ***objects;
    StageAreaCounts counts;

    stage->unused_status = 0;
    stage->buffer = syMalloc(sizeof(Stage2Displays));
    clear_bytes(stage->buffer, sizeof(Stage2Displays));
    get_play_state();
    cell = stage_initial_cell();
    mask = stage_group_options();
    stage->npc_groups = mission_npc_groups();
    stage->cell_objects = mission_cell_objects();
    limit = stage_time_limit();
    area = stage2_attract_data[cell];
    objects = stage2_object_lists;
    select_stage2_cells(mask);

    reset_stage_cells();
    counts = stage2_area_cell_counts;
    init_stage_visibility(change_stage2_area, change_stage2_cell,
                          stage2_visibility, stage2_camera, STAGE2_CELL_COUNT,
                          counts.counts, cell);
    set_effect_map(stage2_volumes_map);
    if (limit) {
        set_stage_timer(stage_timer_ticks(limit));
        set_stage_timeout(stage2_timeout);
    }
    set_stage_quads(stage2_quad_callback, stage2_quads);
    set_view_a(0, 120.0F);
    set_view_b(0, 120.0F);
    set_stage_view(0, 200.0F);
    set_range_a(300.0F, 110.0F);
    set_stage_range(800.0F, 300.0F);
    set_range_c(1000.0F, 500.0F);
    set_stage_backdrop(stage2_backdrop_a, stage2_backdrop_b, stage2_backdrop_c,
                       stage2_backdrop_a_texture, stage2_backdrop_b_texture,
                       stage2_backdrop_c_texture, 0, BACKDROP_B_SPEED, 0);
    init_cell_light(stage2_lights, 1.0F, 0.8F, 0.5F, -1.0F, -0.7F, 1.0F, 1.0F,
                    0.3F);
    init_cell_colors(&light_color, &light_dark_color, &light_source, 255, 255,
                     191, 90, 55, 69, -1.0F, -0.4F, -1.0F, stage2_color_lights);
    set_stage_backdrop_mode(0);
    init_stage_events(task, spawn_stage2_model);
    init_stage_targets(task, stage2_targets_complete, objects);
    init_stage2_areas(task, area);
    init_stage2_area_switch(task);
    init_stage2_factories(task);
    init_stage2_collision(task);
    init_stage2_displays(task);
    change_stage2_objects(task, cell, -1);
    start_stage_targets(task);
    spawn_stage2_display(task, area);
    select_cell_light(cell);
    select_cell_colors(cell);
    update_stage2_backdrop(cell);
    update_stage2_ranges(cell);
    update_stage2_color(cell);
}

void finish_kogane_stage(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    disable_cell_light();
    disable_cell_colors();
    delete_stage_triggers(task);
    stop_stage_targets(task);
    stop_stage2_areas(task);
    end_stage2_area_switch(task);
    delete_stage2_objects(task);
    free_stage2_collision(task);
    delete_stage2_displays(task);
    disable_stage_visibility();
    clear_effect_map();
    if (stage->buffer) {
        syFree(stage->buffer);
        stage->buffer = 0;
    }
}

int update_kogane_stage(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        set_stage_reference(&player->position);
        set_stage_velocity(&player->velocity, player->speed);
        set_camera_position(&player->position);
    }
    update_stage_cells();
    register_stage2_collision(task);
    update_stage_triggers(task);
    update_stage_targets(task);
    update_stage2_areas(task);
    /* a sweep that crosses several planes takes the offset of the first one
     * registered. this order is their priority */
    register_stage_plane(&stage2_plane_0);
    register_stage_plane(&stage2_plane_1);
    register_stage_plane(&stage2_plane_2);
    register_stage_plane(&stage2_plane_3);
    register_stage_plane(&stage2_plane_4);
    register_stage_plane(&stage2_plane_5);
    register_stage_plane(&stage2_plane_6);
    register_stage_plane(&stage2_plane_7);
    register_stage_plane(&stage2_plane_8);
    register_stage_plane(&stage2_plane_9);
    register_stage_plane(&stage2_plane_10);
    register_stage_plane(&stage2_plane_11);
    register_stage_plane(&stage2_plane_12);
    register_stage_plane(&stage2_plane_13);
    update_stage2_volumes();
    stage2_update_hook();
    update_stage2_sound((StageGroupTask *)task);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    return STAGE_RUNNING;
}

void draw_kogane_stage(Task *task)
{
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    draw_stage2_cells(task);
    draw_centered_backdrop();
}

void draw_child_kogane_stage(Command *cmd)
{
    StageGroupChild *child = (StageGroupChild *)cmd;
    update_stage_view(&current_camera);
    step_cell_lighting();
    apply_cell_lighting();
    draw_stage2_cells(child->parent);
    draw_centered_backdrop();
}

void update_stage2_lighting(int cell);

void update_stage2_sound(StageGroupTask *stage)
{
    Task *parent;

    if (attract_playback) {
        return;
    }
    parent = find_task(TASK_HUD_ROOT);
    if (!parent) {
        return;
    }
    if (camera_distance_squared(&stage2_sound_position) < SOUND_DISTANCE_SQ) {
        if (stage2_sound_timer % GAME_TICKS_PER_SECOND == 0 &&
            !stage->effects[0]) {
            stage->effects[0] =
                play_effect(EFFECT_POSITIONAL, parent, &stage2_sound_position,
                            BANK_STAGE_MIDI, 6, -1);
        }
        if (stage->effects[0]) {
            if (stage->effects[0]->finished) {
                delete_task(&stage->effects[0]->task);
                stage->effects[0] = 0;
            } else {
                position_effect(stage->effects[0], &stage2_sound_position);
            }
        }
    } else if (stage->effects[0]) {
        delete_task(&stage->effects[0]->task);
        stage->effects[0] = 0;
    }
    ++stage2_sound_timer;
}

#pragma opt_common_subs on
void update_stage2_volumes(void)
{
    Task *stage, *other;
    ConvexVolume **volume;

    (void)get_stage_area();
    stage = find_task(TASK_STAGE);
    if (stage2_contact) {
        create_area_effect(stage, stage2_contact);
        stage2_contact = 0;
        other = find_task(TASK_ROUTE_MARKER);
        if (other) {
            delete_task(other);
        }
    }
    switch (get_stage_area()) {
    case 0:
        for (volume = stage2_volumes_0; *volume; ++volume) {
            register_respawn_volume(*volume, &stage2_respawn_0,
                                    &stage2_contact);
        }
        break;
    case 1:
        for (volume = stage2_volumes_1; *volume; ++volume) {
            register_respawn_volume(*volume, &stage2_respawn_1,
                                    &stage2_contact);
        }
        break;
    case 3:
        if (get_stage_cell() != 86 && get_stage_cell() != 87) {
            for (volume = stage2_volumes_2; *volume; ++volume) {
                register_respawn_volume(*volume, &stage2_respawn_2,
                                        &stage2_contact);
            }
        } else {
            for (volume = stage2_volumes_0; *volume; ++volume) {
                register_respawn_volume(*volume, &stage2_respawn_0,
                                        &stage2_contact);
            }
        }
        break;
    }
}

void stage2_update_hook(void)
{
}

void change_stage2_area(int area, int previous)
{
    (void)area;
    find_task(TASK_STAGE);
}

void change_stage2_cell(int cell, int old)
{
    Task *stage = find_task(TASK_STAGE);
    change_stage2_objects(stage, cell, old);
    switch_stage2_area(stage, cell, old);
    change_stage2_display_cell(stage, cell, old);
    switch_stage2_cell_textures(stage, cell, old);
    update_stage2_lighting(cell);
    update_stage2_backdrop(cell);
    update_stage2_ranges(cell);
    update_stage2_color(cell);
}

void update_stage2_lighting(int cell)
{
    fade_to_cell_light(cell, 10);
    fade_to_cell_colors(cell, 10);
}

/* entering a cell in HIDE_BACKDROP_CELLS hides the backdrop. entering one in
 * SHOW_BACKDROP_CELLS shows it again. any other cell keeps what the last of
 * them set. update_stage2_color switches the background between OPAQUE_BLACK
 * and BACK_COLOR on the same cells. it does so only while a TASK_HUD_ROOT task
 * exists */
#define HIDE_BACKDROP_CELLS(action)                                            \
    case 54:                                                                   \
        action;                                                                \
        break;                                                                 \
    case 55:                                                                   \
        action;                                                                \
        break;                                                                 \
    case 60:                                                                   \
        action;                                                                \
        break;                                                                 \
    case 99:                                                                   \
        action;                                                                \
        break;                                                                 \
    case 102:                                                                  \
        action;                                                                \
        break;                                                                 \
    case 105:                                                                  \
        action;                                                                \
        break;                                                                 \
    case 106:                                                                  \
        action;                                                                \
        break;                                                                 \
    case 109:                                                                  \
        action;                                                                \
        break

#define SHOW_BACKDROP_CELLS(action)                                            \
    case 36:                                                                   \
        action;                                                                \
        break;                                                                 \
    case 101:                                                                  \
        action;                                                                \
        break;                                                                 \
    case 104:                                                                  \
        action;                                                                \
        break;                                                                 \
    case 108:                                                                  \
        action;                                                                \
        break

void update_stage2_backdrop(int cell)
{
    switch (cell) {
        HIDE_BACKDROP_CELLS(set_stage_backdrop(0, 0, 0, 0, 0, 0, 0, 0, 0));
        SHOW_BACKDROP_CELLS(set_stage_backdrop(
            stage2_backdrop_a, stage2_backdrop_b, stage2_backdrop_c,
            stage2_backdrop_a_texture, stage2_backdrop_b_texture,
            stage2_backdrop_c_texture, 0, BACKDROP_B_SPEED, 0));
    }
}

void update_stage2_color(int cell)
{
    if (!find_task(TASK_HUD_ROOT)) {
        return;
    }
    switch (cell) {
        HIDE_BACKDROP_CELLS(
            njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK));
        SHOW_BACKDROP_CELLS(njSetBackColor(BACK_COLOR, BACK_COLOR, BACK_COLOR));
    }
}

#undef HIDE_BACKDROP_CELLS
#undef SHOW_BACKDROP_CELLS

#define RANGE(cell, near_radius, near_offset, far_radius, far_offset)          \
    case cell:                                                                 \
        set_stage_range(near_radius, near_offset);                             \
        set_range_c(far_radius, far_offset);                                   \
        break

#define SHORT_RANGE(cell) RANGE(cell, 500.0F, 300.0F, 1000.0F, 500.0F)
#define MEDIUM_RANGE(cell) RANGE(cell, 1500.0F, 1000.0F, 1500.0F, 1000.0F)
#define LONG_RANGE(cell) RANGE(cell, 2000.0F, 1500.0F, 2000.0F, 1500.0F)

void update_stage2_ranges(int cell)
{
    switch (cell) {
        LONG_RANGE(1);
        LONG_RANGE(2);
        LONG_RANGE(3);
        LONG_RANGE(4);
        SHORT_RANGE(6);
        SHORT_RANGE(8);
        SHORT_RANGE(10);
        SHORT_RANGE(12);
        SHORT_RANGE(17);
        SHORT_RANGE(36);
        MEDIUM_RANGE(37);
        SHORT_RANGE(43);
        SHORT_RANGE(46);
        SHORT_RANGE(47);
        SHORT_RANGE(101);
        SHORT_RANGE(50);
        SHORT_RANGE(105);
        SHORT_RANGE(106);
        MEDIUM_RANGE(62);
        MEDIUM_RANGE(63);
        MEDIUM_RANGE(66);
        MEDIUM_RANGE(74);
        MEDIUM_RANGE(76);
        LONG_RANGE(111);
        LONG_RANGE(112);
        SHORT_RANGE(113);
    }
}

#undef SHORT_RANGE
#undef MEDIUM_RANGE
#undef LONG_RANGE
#undef RANGE

void stage2_quad_callback(unsigned index, int result)
{
    (void)index;
    (void)result;
    find_task(TASK_STAGE);
}

void stage2_targets_complete(Task *task)
{
    (void)task;
}

void stage2_timeout(void)
{
}
