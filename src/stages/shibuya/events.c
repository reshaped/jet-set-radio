#include "timing.h"
#include "stages/lights.h"
#include "event/attract.h"
#include "stages/resources.h"
#include "stages/shibuya/spawn.h"
#include "sound/playback.h"
#include "collision/regions.h"
#include "stages/stage_areas.h"
#include "stages/shibuya/district.h"
#include "task/attract_switch.h"

/* update_stage1_sound plays each sound while the camera is within 500 units
 * of its point. it starts one only every SOUND_PERIOD_SECONDS */
#define SOUND_DISTANCE_SQ 250000.0F
#define SOUND_PERIOD_SECONDS 30

/* start_shibuya_stage also sets this view offset. cells 3, 38, 40 and 42 set
 * their own. leaving one restores this */
#define DEFAULT_VIEW_OFFSET 350.0F

void update_stage1_lighting(int cell);

void update_stage1_regions(Task *task)
{
    if (find_task(TASK_HUD_ROOT)) {
        register_regions(&stage1_regions);
        update_stage1_area_switch(task);
    }
}

#pragma opt_common_subs off
static inline void play_stage1_sound(StageGroupTask *stage, Task *parent,
                                     int slot, int sound, Vec3 *position)
{
    if (camera_distance_squared(position) < SOUND_DISTANCE_SQ) {
        if (stage1_sound_timer %
                    (SOUND_PERIOD_SECONDS * GAME_TICKS_PER_SECOND) ==
                0 &&
            !stage->effects[slot]) {
            stage->effects[slot] =
                play_effect(0, parent, position, 18, sound, -1);
        }
        if (stage->effects[slot]) {
            if (stage->effects[slot]->finished) {
                delete_task(&stage->effects[slot]->task);
                stage->effects[slot] = 0;
            } else {
                position_effect(stage->effects[slot], position);
            }
        }
    } else if (stage->effects[slot]) {
        delete_task(&stage->effects[slot]->task);
        stage->effects[slot] = 0;
    }
}

void update_stage1_sound(StageGroupTask *stage)
{
    Task *parent;

    if (attract_playback) {
        return;
    }
    parent = find_task(TASK_HUD_ROOT);
    if (!parent) {
        return;
    }
    play_stage1_sound(stage, parent, 0, 1, &stage1_sound_position_a);
    play_stage1_sound(stage, parent, 1, 3, &stage1_sound_position_b);
    ++stage1_sound_timer;
}
#pragma opt_common_subs on

void change_stage1_area(int area, int previous)
{
    (void)area;
    find_task(TASK_STAGE);
}

void change_stage1_cell(int cell, int old)
{
    StageGroupTask *stage = (StageGroupTask *)find_task(TASK_STAGE);

    change_stage1_objects(&stage->task, cell, old);
    switch_stage1_cell_textures(&stage->task, cell, old);
    update_stage1_lighting(cell);
    /* entering cells 11 to 16 sets bits of stage1_cell_flags, one bit for
     * cells 14 and 15 together. nothing reads the flags */
    switch (cell) {
    case 13:
        stage->stage1_cell_flags |= 1;
        break;
    case 11:
        stage->stage1_cell_flags |= 2;
        break;
    case 12:
        stage->stage1_cell_flags |= 4;
        break;
    case 14:
    case 15:
        stage->stage1_cell_flags |= 8;
        break;
    case 16:
        stage->stage1_cell_flags |= 16;
        break;
    }
    if (cell == 3) {
        set_stage_view(0, 2000.0F);
    }
    if (old == 3) {
        set_stage_view(0, DEFAULT_VIEW_OFFSET);
    }
    if (old == 42 || old == 40 || old == 38) {
        set_stage_view(0, DEFAULT_VIEW_OFFSET);
    }
    if (cell == 42 || cell == 40 || cell == 38) {
        set_stage_view(0, 600.0F);
    }
}

void update_stage1_lighting(int cell)
{
    fade_to_cell_colors(cell, 30);
}

void stage1_quad_callback(unsigned index, int result)
{
    Task *task = find_task(TASK_STAGE);

    switch_stage1_area(task, index, result);
    stage1_area_quad_callback(task, index, result);
}

void stage1_targets_complete(Task *task)
{
    (void)task;
}

void stage1_timeout(void)
{
}
