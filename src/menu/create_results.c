#include "hud/tricks.h"
#include "timing.h"
#include "event/letterbox.h"
#include "stages/stage_time.h"
#include "graffiti/graffiti.h"
#include "menu/results.h"

Task *create_results_task(Task *parent)
{
    if (find_task(TASK_ROUTE_MARKER)) {
        delete_task(find_task(TASK_ROUTE_MARKER));
    }
    if (find_task(TASK_RESULTS)) {
        return 0;
    }
    return create_task(parent, (TaskCallback)update_results_task,
                       (TaskCallback)draw_results_task,
                       (TaskCallback)init_results_task,
                       (TaskCallback)destroy_results_task, sizeof(StageResults),
                       TASK_RESULTS, 0);
}

void init_results_task(StageResults *results)
{
    int mode = get_play_state();

    results->state = RESULT_START;
    results->color = 0xffffff;
    results->alpha = 0;
    results->motion_frame = 0;
    results->ticks = 0;
    results->timer = 0;
    results->record_frame = 0;
    results->tally_done = 0;
    results->graffiti = graffiti_count;
    results->layout = result_layouts[mode];
    results->stage = get_stage_id();
    results->bars = ensure_menu_letterbox(&results->task);
    set_menu_letterbox_depth(results->bars, -0.2F);
    results->seconds = get_stage_timer() / GAME_TICKS_PER_SECOND;
    results->displayed = get_trick_points();
    results->total = get_trick_points();
    stage_rank_thresholds();
    find_task(TASK_PLAYER);
    results->new_record = 0;
}
