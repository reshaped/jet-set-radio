#include "enemy/squad/enemy_squads.h"
#include "task/task.h"

#pragma aligndata8(squad_group_states)
TaskCallback squad_group_states[] = {
    squad_group_start,
    squad_group_wait_for_path,
    squad_group_approach_waypoint,
    squad_group_select_action,
    squad_group_follow_route,
    squad_group_follow_flagged_route,
    squad_group_follow_timed_route,
    squad_group_turnaround,
    squad_group_adjust_height,
    squad_group_signal_chain,
    squad_group_signal_mode,
    squad_group_track_target,
    squad_group_leave_vertical,
    squad_group_brake_and_resume,
};
