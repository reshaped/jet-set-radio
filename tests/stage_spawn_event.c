#include <assert.h>
#include "stages/stage_events.h"
#include "stages/spawn_task.h"

static StageEvent events[3] = {{.type = EVENT_SPAWN_MODEL},
                               {.type = EVENT_SPAWN_MODEL},
                               {.type = EVENT_END}};
static StageEvent *lists[] = {events, 0};
static StageEvent reference = {.type = EVENT_DELETE_MODEL};
static Task owner;
static SpawnTask child;
static int available, spawned, deleted;

StageEvent **stage_event_lists(void)
{
    return lists;
}

/* each model handler but spawn_event_model looks up TASK_EVENT_MODELS.
 * delete_stage_events deletes a spawned model only while TASK_STAGE_EFFECTS
 * is live */
Task *find_task(int id)
{
    return available && (id == TASK_STAGE_EFFECTS || id == TASK_EVENT_MODELS)
               ? &owner
               : 0;
}

void delete_task(Task *task)
{
    assert(task == &child.task);
    ++deleted;
}

static void spawn(StageSpawn *record)
{
    assert(record == &events[0].data.spawn);
    assert(record->model == 7 && record->motion == 3);
    assert(record->phase == 500 && record->speed == 125);
    record->child = &child.task;
    ++spawned;
}

int main(void)
{
    StageSpawn *record = &events[0].data.spawn;
    reference.data.target = &events[0];
    record->model = 7;
    record->motion = 3;
    record->phase = 500;
    record->speed = 125;

    set_spawn_callback(0);
    spawn_event_model(&owner, events);
    assert(!spawned && !record->child);
    set_spawn_callback(spawn);
    spawn_event_model(&owner, events);
    assert(spawned == 1 && record->child == &child.task);

    activate_event_model(&owner, &reference);
    delete_event_model(&owner, &reference);
    assert(!deleted && child.state == SPAWN_WAIT && record->child);
    available = 1;
    activate_event_model(&owner, &reference);
    assert(child.state == SPAWN_PLAY);
    child.state = SPAWN_REMOVE;
    activate_event_model(&owner, &reference);
    assert(child.state == SPAWN_REMOVE);
    delete_event_model(&owner, &reference);
    delete_event_model(&owner, &reference);
    assert(deleted == 1 && !record->child);

    events[1].data.spawn.child = &child.task;
    delete_event_models(&owner, &reference);
    assert(deleted == 2 && !events[1].data.spawn.child);
    spawn_event_model(&owner, events);
    clear_stage_events(events);
    assert(!record->child && deleted == 2);
    spawn_event_model(&owner, events);
    delete_stage_events(events);
    assert(!record->child && deleted == 3);
    assert(record->speed == 125 && record->model == 7);
    return 0;
}
