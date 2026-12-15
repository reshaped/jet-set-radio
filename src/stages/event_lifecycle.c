#include "event_handlers.h"
#include "stage_triggers.h"
#include "event_crossings.h"

void init_stage_events(Task *parent, StageSpawnCallback callback)
{
    CrossingEvent *crossing = stage_crossing_events();
    TrickEvent *tricks = stage_trick_events();
    AreaThreshold *areas = stage_area_thresholds();
    TargetEvent *targets = stage_target_events();
    ResultEvent *results = stage_result_events();
    EnemyFlagEvent *flag_1 = stage_first_enemy_flags();
    EnemyFlagEvent *flag_2 = stage_second_enemy_flags();
    SelectionEvent *selections = stage_selection_events();
    StageEvent *events = stage_events();
    StageEvent **lists = stage_event_lists();

    set_crossing_events(parent, crossing);
    set_trick_events(parent, tricks);
    set_area_thresholds(parent, areas);
    set_target_events(parent, targets);
    set_result_events(parent, results);
    set_enemy_flag_1_events(parent, flag_1);
    set_enemy_flag_2_events(parent, flag_2);
    set_selection_events(parent, selections);
    reset_stage_event_lists(parent);
    set_target_event_lists(parent, lists);
    init_enemy_events(parent);
    init_slot_events(parent);
    init_model_events(parent);
    init_result_tasks(parent);
    init_camera_events(parent);
    init_replay_events(parent);
    init_message_events(parent);
    init_clear_events(parent);
    init_failure_events(parent);
    init_stage_commands(parent);
    init_attract_events(parent);
    init_stage_command_flag(parent);
    init_route_marker_events(parent);
    set_spawn_callback(callback);
    spawn_stage_events(parent, events);
}

void delete_stage_triggers(Task *parent)
{
    delete_crossing_events(parent);
    delete_trick_events(parent);
    delete_area_thresholds(parent);
    delete_target_events(parent);
    delete_result_events(parent);
    delete_enemy_flag_1_events(parent);
    delete_enemy_flag_2_events(parent);
    delete_selection_events(parent);
    delete_stage_event_lists(parent);
    delete_target_event_lists(parent);
    clear_enemy_events(parent);
    clear_slot_events(parent);
    clear_model_events(parent);
    clear_result_tasks(parent);
    clear_camera_events(parent);
    clear_replay_events(parent);
    clear_message_events(parent);
    reset_clear_events(parent);
    reset_failure_events(parent);
    clear_stage_commands(parent);
    clear_attract_events(parent);
    finish_stage_command_events(parent);
    clear_route_marker_events(parent);
}

void clear_stage_triggers(Task *parent)
{
    clear_crossing_events(parent);
    clear_trick_events(parent);
    clear_area_thresholds(parent);
    clear_target_events(parent);
    clear_result_events(parent);
    clear_enemy_flag_1_events(parent);
    clear_enemy_flag_2_events(parent);
    clear_selection_events(parent);
    clear_stage_event_lists(parent);
    clear_target_event_lists(parent);
    clear_enemy_events(parent);
    clear_slot_events(parent);
    clear_model_events(parent);
    clear_result_tasks(parent);
    clear_camera_events(parent);
    clear_replay_events(parent);
    clear_message_events(parent);
    reset_clear_events(parent);
    reset_failure_events(parent);
    clear_stage_commands(parent);
    clear_attract_events(parent);
    finish_stage_command_events(parent);
    clear_route_marker_events(parent);
}
