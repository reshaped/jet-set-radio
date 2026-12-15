#include "stages/bantam/motion.h"
#include "menu/training.h"
#include "task/attract_readiness.h"
#include "stages/group.h"
#include "event_handlers.h"
#include "stages/stage_parents.h"
#include "event_crossings.h"
#include "object/route_marker.h"
#include "object/stage_play.h"

int stage_command_flag;

void init_attract_events(Task *parent)
{
}

void clear_attract_events(Task *parent)
{
}

void show_attract_marker(Task *parent, StageEvent *event)
{
    Task *owner = find_task(TASK_HUD_ROOT);
    Task *child = find_task(TASK_ROUTE_MARKER);
    if (owner) {
        StageEventData *data = &event->data;
        int x = data->values[0];
        int y = data->values[1];
        int z = data->values[2];
        if (!child) {
            if (create_route_marker(owner)) {
                show_route_marker(MARKER_DEFAULT, x, y, z);
            }
        } else {
            show_route_marker(MARKER_DEFAULT, x, y, z);
        }
    }
}

void delete_attract_marker(Task *parent, StageEvent *event)
{
    Task *child = find_task(TASK_ROUTE_MARKER);
    if (child) {
        delete_task(child);
    }
}

void advance_attract_event(Task *parent, StageEvent *event)
{
    set_play_step_unless_ending(PLAY_EXIT);
}

void init_stage_command_flag(Task *parent)
{
    stage_command_flag = 0;
}

void finish_stage_command_events(Task *parent)
{
}

void start_attract_loading(Task *parent, StageEvent *event)
{
    if (find_task(area_loader_id)) {
        Task *owner = find_task(TASK_HUD_ROOT);
        if (owner && !find_task(TASK_AREA_LOADING)) {
            create_loading_task(owner, event->data.values);
        }
    }
}

void set_crossing_mask(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    unsigned index = data->values[0];
    int mask = data->values[1];
#ifdef NONMATCHING
    CrossingEvent *entry = stage_crossing_events();
    if (!entry) {
        return;
    }
    for (; entry->shape; ++entry) {
        if (!index--) {
            entry->mask = mask;
            return;
        }
    }
#else
    unsigned offset = ((index << 2) + (unsigned)index) * sizeof(int);
    CrossingEvent *entry =
        (CrossingEvent *)((char *)stage_crossing_events() + offset);
    if (entry) {
        entry->mask = mask;
    }
#endif
}

void event_start_random_motion(Task *parent, StageEvent *event)
{
    start_stage5_random_motion();
}

void event_stop_random_motion(Task *parent, StageEvent *event)
{
    stop_stage5_random_motion();
}

void event_start_stage5_motion(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    int track = data->values[0];
    float frame = (unsigned)data->values[1];
    float speed = (unsigned)data->values[2] / 100.0F;
    play_stage5_motion(track, frame, speed);
}

void event_start_training(Task *parent, StageEvent *event)
{
    ensure_training_task();
}

void event_stop_training(Task *parent, StageEvent *event)
{
    delete_training_task();
}

int get_stage_command_flag(void)
{
    return stage_command_flag;
}

void set_stage_command_flag(Task *parent, StageEvent *event)
{
    stage_command_flag = 1;
}

void clear_stage_command_flag(Task *parent, StageEvent *event)
{
    stage_command_flag = 0;
}
