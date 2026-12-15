#include "stages/resources.h"
#include "stages/benten/district.h"
#include "object/area_events.h"
#include "stages/stage_areas.h"
#include "object/stage_play.h"
#include "save/settings.h"

void change_stage3_area(int area, int previous)
{
    Task *task = find_task(TASK_STAGE);

    area_change_below_passage(task, area);
}

void change_stage3_cell(int cell, int previous)
{
    Task *task = find_task(TASK_STAGE);

    change_stage3_objects(task, cell, previous);
    update_stage3_lighting(cell);
}

void stage3_quad_callback(unsigned index, int result)
{
    Task *task = find_task(TASK_STAGE);

    switch_stage3_zone(task, index, result);
    trigger_stage3_motion(index, result);
    switch_stage3_area(task, index, result);
    switch (index) {
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
        if (!(result & QUAD_FORWARD)) {
            set_play_step_unless_ending(PLAY_EXIT);
        }
        break;
    case 22:
    case 27:
    case 28:
        if (get_stage_id() == PROGRESS_BENTEN_2 && (result & QUAD_FORWARD)) {
            set_play_step_unless_ending(PLAY_EXIT);
        }
        break;
    case 23:
    case 24:
    case 25:
    case 26:
    case 29:
    case 30:
        if (get_stage_id() == PROGRESS_BENTEN_2 && !(result & QUAD_FORWARD)) {
            set_play_step_unless_ending(PLAY_EXIT);
        }
        break;
    case 31:
        if (get_stage_id() == PROGRESS_BENTEN_3 && (result & QUAD_FORWARD)) {
            set_play_step_unless_ending(PLAY_EXIT);
        }
        break;
    case 32:
        if (get_stage_id() == PROGRESS_BENTEN_3 && !(result & QUAD_FORWARD)) {
            set_play_step_unless_ending(PLAY_EXIT);
        }
        break;
    }
}

void init_stage3_lighting(void)
{
    light_source.x = -1.0F;
    light_source.y = -1.0F;
    light_source.z = -1.0F;
    light_color = 0xffffffa6;
    light_dark_color = 0xff003e7e;
}
