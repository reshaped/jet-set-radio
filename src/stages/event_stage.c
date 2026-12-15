#include "event_handlers.h"
#include "stages/stage_events.h"
#include "task/stage_task.h"
#include "object/mission_set.h"
#include "draw/fade.h"
#include "archives/requests.h"
#include "task/attract_readiness.h"

void set_current_record_id(int value);
void set_current_mission_id(int value);
void set_next_record_id(int value);
void set_next_mission_id(int value);

void init_stage_commands(Task *parent)
{
}

void clear_stage_commands(Task *parent)
{
}

void event_set_record(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    set_current_record_id(data->values[0]);
}

void event_set_mission(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    set_current_mission_id(data->values[0]);
}

void event_set_next_record(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    set_next_record_id(data->values[0]);
}

void event_set_next_mission(Task *parent, StageEvent *event)
{
    StageEventData *data = &event->data;
    set_next_mission_id(data->values[0]);
}

void event_restart_stage(Task *parent, StageEvent *event)
{
    restart_stage();
}

void set_current_record_id(int value)
{
    StageTask *stage = (StageTask *)find_task(TASK_STAGE_RUN);
    if (stage) {
        stage->record = value;
    }
}

void set_current_mission_id(int value)
{
    StageTask *stage = (StageTask *)find_task(TASK_STAGE_RUN);
    if (stage) {
        stage->mission = value;
    }
}

void set_next_record_id(int value)
{
    StageTask *stage = (StageTask *)find_task(TASK_STAGE_RUN);
    if (stage) {
        stage->next_record = value;
    }
}

void set_next_mission_id(int value)
{
    StageTask *stage = (StageTask *)find_task(TASK_STAGE_RUN);
    if (stage) {
        stage->next_mission = value;
    }
}

void restart_stage(void)
{
    StageTask *stage = (StageTask *)find_task(TASK_STAGE_RUN);
    if (stage) {
        Task *child = find_task(TASK_PLAY);
        if (child) {
            delete_task(child);
            stage->mission = stage->next_mission;
            stage->record = stage->next_record;
            /* update_stage then selects the new IDs' records */
            stage->state = STAGE_SELECT_MISSION;
        }
    }
}

void delete_stage_task(void)
{
    Task *stage = find_task(TASK_STAGE_RUN);
    if (stage) {
        delete_task(stage);
    }
}

void init_stage(Task *task, void *arg)
{
    StageTask *stage;
#ifdef JGR_JP
    restore_zako_sound();
#endif
    stage = (StageTask *)task;
    stage->selection = arg;
    stage->group = stage->selection->stage_group;
    stage->state = STAGE_INIT;
    stage->loaded = 0;
    stage->unused_status = 0;
    cover_screen();
}

void destroy_stage(Task *task)
{
    select_stage_record(0);
    select_mission_set(0);
    stop_area_loading();
}
