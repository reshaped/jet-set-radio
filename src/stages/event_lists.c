#include "stage_events.h"

/* the results the skater's triggers write through
 * stage_trigger_result_address */
#define TRIGGER_SUCCESS 1
#define TRIGGER_FAILURE 2

/* the playback writes 1 here once its end record plays. nothing reads it */
int stage_playback_complete;
int stage_second_list_ran;
int stage_first_list_ran;
int stage_trigger_result;

int *stage_trigger_result_address(void)
{
    return &stage_trigger_result;
}

int *stage_playback_complete_address(void)
{
    return &stage_playback_complete;
}

void reset_stage_event_lists(Task *parent)
{
    stage_trigger_result = 0;
    stage_first_list_ran = 0;
    stage_second_list_ran = 0;
}

void delete_stage_event_lists(Task *parent)
{
    stage_trigger_result = 0;
    stage_first_list_ran = 0;
    stage_second_list_ran = 0;
    delete_stage_events(stage_first_event_list());
    delete_stage_events(stage_second_event_list());
}

void clear_stage_event_lists(Task *parent)
{
    stage_trigger_result = 0;
    stage_first_list_ran = 0;
    stage_second_list_ran = 0;
    clear_stage_events(stage_first_event_list());
    clear_stage_events(stage_second_event_list());
}

/* each list runs once until a reset */
void update_stage_event_lists(Task *parent)
{
    if (!stage_first_list_ran && stage_trigger_result == TRIGGER_SUCCESS) {
        stage_first_list_ran = 1;
        dispatch_stage_event_list(parent, stage_first_event_list());
    } else if (!stage_second_list_ran &&
               stage_trigger_result == TRIGGER_FAILURE) {
        stage_second_list_ran = 1;
        dispatch_stage_event_list(parent, stage_second_event_list());
    }
}

void dispatch_stage_event_list(Task *parent, StageEvent *event)
{
    spawn_stage_events(parent, event);
}
