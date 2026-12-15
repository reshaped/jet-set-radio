#include "event_handlers.h"
#include "stage_triggers.h"
#include "event_crossings.h"

#define TRIGGER_PERIOD 9

unsigned stage_trigger_tick;

/* each trigger check runs once in TRIGGER_PERIOD ticks, no two on the same
 * tick. update_stage_event_lists runs every tick */
void update_stage_triggers(Task *parent)
{
    if (stage_trigger_tick % TRIGGER_PERIOD == 0) {
        update_crossing_events(parent);
    }
    if ((stage_trigger_tick + 2) % TRIGGER_PERIOD == 0) {
        update_target_events(parent);
    }
    if ((stage_trigger_tick + 1) % TRIGGER_PERIOD == 0) {
        update_area_thresholds(parent);
    }
    if ((stage_trigger_tick + 3) % TRIGGER_PERIOD == 0) {
        update_result_events(parent);
    }
    if ((stage_trigger_tick + 4) % TRIGGER_PERIOD == 0) {
        update_trick_events(parent);
    }
    if ((stage_trigger_tick + 5) % TRIGGER_PERIOD == 0) {
        update_enemy_flag_1_events(parent);
    }
    if ((stage_trigger_tick + 6) % TRIGGER_PERIOD == 0) {
        update_enemy_flag_2_events(parent);
    }
    update_stage_event_lists(parent);
    if ((stage_trigger_tick + 7) % TRIGGER_PERIOD == 0) {
        update_selection_events(parent);
    }
    if ((stage_trigger_tick + 8) % TRIGGER_PERIOD == 0) {
        update_event_target_counts(parent);
    }
    ++stage_trigger_tick;
}

void spawn_stage_events(Task *parent, StageEvent *event)
{
    if (event) {
        while (event->type) {
            switch (event->type) {
            case EVENT_SIGNAL_ENEMY:
                signal_target_enemy(parent, event);
                break;
            case EVENT_SPAWN_ENEMY:
                spawn_enemy_event(parent, event);
                break;
            case EVENT_SPAWN_LINKED_ENEMY:
                spawn_linked_enemy_event(parent, event);
                break;
            case EVENT_DELETE_ENEMY:
                delete_target_enemy(parent, event);
                break;
            case EVENT_DELETE_ENEMIES:
                delete_stage_enemies(parent, event);
                break;
            case EVENT_STOP_ENEMY:
                stop_target_enemy(parent, event);
                break;
            case EVENT_SET_ENEMY_TRIGGERS:
                set_enemy_triggers(parent, event);
                break;
            case EVENT_SET_SLOT:
                set_stage_slot(parent, event);
                break;
            case EVENT_DELETE_SLOT:
                delete_stage_slot(parent, event);
                break;
            case EVENT_UNUSED_SLOT:
                unused_slot_event(parent, event);
                break;
            case EVENT_SPAWN_MODEL:
                spawn_event_model(parent, event);
                break;
            case EVENT_DELETE_MODEL:
                delete_event_model(parent, event);
                break;
            case EVENT_ACTIVATE_MODEL:
                activate_event_model(parent, event);
                break;
            case EVENT_DELETE_MODELS:
                delete_event_models(parent, event);
                break;
            case EVENT_START_SEQUENCE:
                create_sequence_task(parent, event);
                break;
            case EVENT_DELETE_SEQUENCE:
                delete_sequence_task(parent, event);
                break;
            case EVENT_START_CAMERA:
                start_stage_camera_event(parent, event);
                break;
            case EVENT_PRELOAD_CAMERA:
                preload_stage_camera_event(parent, event);
                break;
            case EVENT_START_REPLAY:
                event_start_replay(parent, event);
                break;
            case EVENT_SHOW_MESSAGE:
                show_stage_message(parent, event);
                break;
            case EVENT_STAGE_CLEAR:
                event_request_stage_clear(parent, event);
                break;
            case EVENT_STAGE_FAILURE:
                event_request_stage_failure(parent, event);
                break;
            case EVENT_SET_RECORD:
                event_set_record(parent, event);
                break;
            case EVENT_SET_MISSION:
                event_set_mission(parent, event);
                break;
            case EVENT_SET_NEXT_RECORD:
                event_set_next_record(parent, event);
                break;
            case EVENT_SET_NEXT_MISSION:
                event_set_next_mission(parent, event);
                break;
            case EVENT_RESTART_STAGE:
                event_restart_stage(parent, event);
                break;
            case EVENT_SHOW_ATTRACT_MARKER:
                show_attract_marker(parent, event);
                break;
            case EVENT_DELETE_ATTRACT_MARKER:
                delete_attract_marker(parent, event);
                break;
            case EVENT_ADVANCE_ATTRACT:
                advance_attract_event(parent, event);
                break;
            case EVENT_LOAD_ATTRACT:
                start_attract_loading(parent, event);
                break;
            case EVENT_SET_CROSSING_MASK:
                set_crossing_mask(parent, event);
                break;
            case EVENT_SHOW_ROUTE_MARKER:
                show_stage_route_marker(parent, event);
                break;
            case EVENT_DELETE_ROUTE_MARKER:
                delete_stage_route_marker(parent, event);
                break;
            case EVENT_SHOW_SELECTION:
                show_mission_selection(parent, event);
                break;
            case EVENT_HIDE_SELECTION:
                hide_mission_selection(parent, event);
                break;
            case EVENT_SELECTION_EFFECT:
                play_selection_effect(parent, event);
                break;
            case EVENT_START_RANDOM_MOTION:
                event_start_random_motion(parent, event);
                break;
            case EVENT_STOP_RANDOM_MOTION:
                event_stop_random_motion(parent, event);
                break;
            case EVENT_START_STAGE5_MOTION:
                event_start_stage5_motion(parent, event);
                break;
            case EVENT_START_TRAINING:
                event_start_training(parent, event);
                break;
            case EVENT_STOP_TRAINING:
                event_stop_training(parent, event);
                break;
            case EVENT_SET_COMMAND_FLAG:
                set_stage_command_flag(parent, event);
                break;
            case EVENT_CLEAR_COMMAND_FLAG:
                clear_stage_command_flag(parent, event);
                break;
            }
            ++event;
        }
    }
}
