#ifndef JGR_EVENT_HANDLERS_H
#define JGR_EVENT_HANDLERS_H

#include "stages/stage_events.h"

/* the enemy, model and sequence commands keep the task they create in their
 * own record. a later command that acts on that task names the record in
 * data.target */

void init_attract_events(Task *parent);
void init_stage_command_flag(Task *parent);
void clear_attract_events(Task *parent);
void finish_stage_command_events(Task *parent);
void show_attract_marker(Task *parent, StageEvent *event);
void delete_attract_marker(Task *parent, StageEvent *event);
void advance_attract_event(Task *parent, StageEvent *event);
void start_attract_loading(Task *parent, StageEvent *event);
void set_crossing_mask(Task *parent, StageEvent *event);
void event_start_random_motion(Task *parent, StageEvent *event);
void event_stop_random_motion(Task *parent, StageEvent *event);
void event_start_stage5_motion(Task *parent, StageEvent *event);
void event_start_training(Task *parent, StageEvent *event);
void event_stop_training(Task *parent, StageEvent *event);
void set_stage_command_flag(Task *parent, StageEvent *event);
void clear_stage_command_flag(Task *parent, StageEvent *event);

void init_model_events(Task *parent);
void init_result_tasks(Task *parent);
void init_camera_events(Task *parent);
void init_clear_events(Task *parent);
void clear_model_events(Task *parent);
void clear_result_tasks(Task *parent);
void clear_camera_events(Task *parent);
void reset_clear_events(Task *parent);
void create_sequence_task(Task *parent, StageEvent *event);
void delete_sequence_task(Task *parent, StageEvent *event);
void start_stage_camera_event(Task *parent, StageEvent *event);
void preload_stage_camera_event(Task *parent, StageEvent *event);
void event_request_stage_clear(Task *parent, StageEvent *event);

void init_enemy_events(Task *parent);
void clear_enemy_events(Task *parent);
void signal_target_enemy(Task *parent, StageEvent *event);
void spawn_enemy_event(Task *parent, StageEvent *event);
void spawn_linked_enemy_event(Task *parent, StageEvent *event);
void delete_target_enemy(Task *parent, StageEvent *event);
void delete_stage_enemies(Task *parent, StageEvent *event);
void stop_target_enemy(Task *parent, StageEvent *event);
void set_enemy_triggers(Task *parent, StageEvent *event);

/* a failure request is dropped while a clear or a time up is pending */
void init_failure_events(Task *parent);
void reset_failure_events(Task *parent);
void event_request_stage_failure(Task *parent, StageEvent *event);

void init_replay_events(Task *parent);
void clear_replay_events(Task *parent);
void event_start_replay(Task *parent, StageEvent *event);

void init_route_marker_events(Task *parent);
void clear_route_marker_events(Task *parent);
void show_stage_route_marker(Task *parent, StageEvent *event);
void delete_stage_route_marker(Task *parent, StageEvent *event);

/* show_mission_selection gives the route guide the mission's graph number
 * data.values[0]. it marks its own record shown, in data.values[1], and no
 * other. it also holds every selection entry until a check finds the guide
 * without ROUTE_REACHED. play_selection_effect starts the effect scene that
 * row data.values[0] holds for the guide's selected target */
void show_mission_selection(Task *parent, StageEvent *event);
void hide_mission_selection(Task *parent, StageEvent *event);
void play_selection_effect(Task *parent, StageEvent *event);

/* set_stage_slot assigns the mission's NPC group number data.values[0] to cell
 * data.values[1]. a cell whose task already runs that group keeps it. the
 * group's task starts only if the current cell sees cell data.values[1].
 * delete_stage_slot deletes cell data.values[0]'s group */
void init_slot_events(Task *parent);
void clear_slot_events(Task *parent);
void set_stage_slot(Task *parent, StageEvent *event);
void delete_stage_slot(Task *parent, StageEvent *event);
void unused_slot_event(Task *parent, StageEvent *event);

/* event_set_record and event_set_mission set the IDs the stage task loads
 * once play ends. event_restart_stage ends play at once. the stage task then
 * loads the IDs event_set_next_record and event_set_next_mission set */
void init_stage_commands(Task *parent);
void clear_stage_commands(Task *parent);
void event_set_record(Task *parent, StageEvent *event);
void event_set_mission(Task *parent, StageEvent *event);
void event_set_next_record(Task *parent, StageEvent *event);
void event_set_next_mission(Task *parent, StageEvent *event);
void event_restart_stage(Task *parent, StageEvent *event);

#endif
