#include "event_handlers.h"
#include "stages/stage_parents.h"
#include "object/stage_play.h"
#include "object/mission_set.h"
#include "player/player_input.h"
#include "task/stage.h"
#include "task/event.h"
#include "stages/spawn_event.h"

static StageSpawnCallback spawn_callback;

void init_model_events(Task *parent)
{
    spawn_callback = 0;
}

void clear_model_events(Task *parent)
{
}

void set_spawn_callback(StageSpawnCallback callback)
{
    spawn_callback = callback;
}

void spawn_event_model(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    if (spawn_callback) {
        spawn_callback(&data->spawn);
    }
}

void delete_event_model(Task *parent, StageEvent *event)
{
    if (find_task(TASK_EVENT_MODELS)) {
#ifdef NONMATCHING
        if (!event->data.target ||
            event->data.target->type != EVENT_SPAWN_MODEL) {
            return;
        }
#endif
        StageEventData *data = &event->data.target->data;
        if (data->spawn.child) {
            delete_task(data->spawn.child);
            data->spawn.child = 0;
        }
    }
}

void activate_event_model(Task *parent, StageEvent *event)
{
    if (find_task(TASK_EVENT_MODELS)) {
#ifdef NONMATCHING
        if (!event->data.target ||
            event->data.target->type != EVENT_SPAWN_MODEL) {
            return;
        }
#endif
        StageEventData *data = &event->data.target->data;
        if (data->spawn.child) {
            activate_stage_spawn(data->spawn.child);
        }
    }
}

void delete_event_models(Task *parent, StageEvent *event)
{
    StageEventData *data;
    if (find_task(TASK_EVENT_MODELS)) {
        StageEvent **lists = stage_event_lists();
        if (lists) {
            while (*lists) {
                StageEvent *entry = *lists;
                while (entry->type) {
                    switch (entry->type) {
                    case EVENT_SPAWN_MODEL:
                        data = &entry->data;
                        if (data->spawn.child) {
                            delete_task(data->spawn.child);
                            data->spawn.child = 0;
                        }
                        break;
                    }
                    ++entry;
                }
                ++lists;
            }
        }
    }
}

void init_clear_events(Task *parent)
{
}

void reset_clear_events(Task *parent)
{
}

void event_request_stage_clear(Task *parent, StageEvent *event)
{
    int busy = timed_clear_requested() || time_up_requested() ||
               stage_failure_requested() || target_clear_requested();
    if (!busy) {
        set_stage_clear_request(1);
    }
}

void init_result_tasks(Task *parent)
{
}

void clear_result_tasks(Task *parent)
{
}

void *mission_event_data(int index)
{
    void **table = mission_event_data_table();
#ifdef NONMATCHING
    if (index < 0) {
        return 0;
    }
#endif
    return table ? table[index] : 0;
}

void init_sequence_task(Task *);
void destroy_sequence_task(Task *);
void update_sequence_task(Task *);

void create_sequence_task(Task *parent, StageEvent *event)
{
    Task *owner = find_task(TASK_EVENT_OBJECTS);
    if (owner) {
        StageEventData *data = &event->data;
        if (!data->sequence.task) {
            Task *task;
            int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            /* @bug with no shared ID free, task is tested without being
             * set */
#ifndef __MWERKS__
            if (id < 0) {
                return;
            }
#endif
            if (id >= 0) {
                task = create_task(owner, update_sequence_task, 0,
                                   init_sequence_task, destroy_sequence_task,
                                   sizeof(Task), id, 0);
            }
            if (task) {
                int slot;
                InputSequence *entry;
                data->sequence.task = task;
                slot = data->sequence.slot;
                entry = mission_event_data(data->sequence.recording);
                if (entry) {
                    switch (get_play_state()) {
                    case PLAY_TRICK_TRIAL:
                    case PLAY_RACE:
                    case PLAY_UNUSED_7:
                    case PLAY_JET_CRUSH:
                        start_player_sequence_alt(data->sequence.task, entry,
                                                  slot, &data->sequence.status);
                        break;
                    default:
                        start_player_sequence(data->sequence.task, entry, slot,
                                              &data->sequence.status);
                        break;
                    }
                }
            }
        }
    }
}

void delete_sequence_task(Task *parent, StageEvent *event)
{
    StageEvent *target = event->data.target;
    if (target && target->type == EVENT_START_SEQUENCE) {
        StageEventData *data = &target->data;
        if (data->sequence.task) {
            delete_task(data->sequence.task);
            data->sequence.task = 0;
        }
    }
}

void init_sequence_task(Task *task)
{
}

void destroy_sequence_task(Task *task)
{
    release_task_id(task->id);
}

void update_sequence_task(Task *task)
{
}

void init_camera_events(Task *parent)
{
}

void clear_camera_events(Task *parent)
{
}

void start_stage_camera_event(Task *parent, StageEvent *event)
{
    start_camera_event(event->data.values[0]);
}

void preload_stage_camera_event(Task *parent, StageEvent *event)
{
    preload_camera_event(event->data.values[0]);
}
