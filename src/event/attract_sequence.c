#include "event/attract.h"
#include "event/demo_replay.h"
#include "object/stage_play.h"
#include "task/scene.h"
#include "game.h"

void init_attract_sequence(Task *task, void *arg)
{
    DemoReplay *seq = (DemoReplay *)task;
    seq->selection = arg;
    seq->entry = (ReplayEntry *)REPLAY_BUFFER;
}

void destroy_attract_sequence(Task *task)
{
    display_enabled = 1;
}

void update_attract_sequence(Task *task)
{
    DemoReplay *seq = (DemoReplay *)task;
    if (!find_task(TASK_PLAY)) {
        if (seq->entry->action != REPLAY_END) {
            create_task_with_arg(task, update_play_task, 0, init_demo_play, 0,
                                 sizeof(PlayTask), TASK_PLAY, seq->selection,
                                 TASK_WHEN_DISABLED);
            seq->entry++;
        } else {
            seq->selection->replay_status = 0;
            delete_task(task);
            display_enabled = 1;
        }
    }
}

void draw_attract_sequence(Task *task)
{
}
