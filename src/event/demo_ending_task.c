#include "event/demo_sequence.h"
#include "sound/music.h"
#include "task/trail.h"
#include "task/factories.h"
#include "event/demo_ending.h"

#define ENDING_FIRST_DEMO_ID 25

void init_demo_ending(DemoEnding *);
void destroy_demo_ending(DemoEnding *);
void update_demo_ending(DemoEnding *);
void draw_demo_ending(DemoEnding *);
void ending_first_demo(DemoEnding *);

Task *create_demo_ending(Task *parent)
{
    return create_task(
        parent, (TaskCallback)update_demo_ending,
        (TaskCallback)draw_demo_ending, (TaskCallback)init_demo_ending,
        (TaskCallback)destroy_demo_ending, sizeof(DemoEnding), TASK_ENDING, 0);
}

void init_demo_ending(DemoEnding *ending)
{
    ending->state = ENDING_START;
    ending->step = 0;
}

void destroy_demo_ending(DemoEnding *ending)
{
}

void update_demo_ending(DemoEnding *ending)
{
    switch (ending->state) {
    case ENDING_START:
        select_ending_music();
        set_ending_state(ending, ENDING_FIRST_DEMO);
        break;
    case ENDING_FIRST_DEMO:
        ending_first_demo(ending);
        break;
    case ENDING_REPLAY:
        ending_replay(ending);
        break;
    case ENDING_LAST_DEMO:
        ending_last_demo(ending);
        break;
    case ENDING_SAVE:
        ending_save_prompt(ending);
        break;
    case ENDING_FINISH:
        delete_task(&ending->task);
        break;
    }
}

void draw_demo_ending(DemoEnding *ending)
{
}

void set_ending_state(DemoEnding *ending, int state)
{
    ending->state = state;
    ending->step = 0;
}

void ending_first_demo(DemoEnding *ending)
{
    switch (ending->step) {
    case ENDING_DEMO_LOAD:
        play_next_demo(ENDING_FIRST_DEMO_ID);
        ending->step = ENDING_DEMO_PLAY;
        break;
    case ENDING_DEMO_PLAY:
        if (!find_task(TASK_TRANSITION)) {
            play_demo(&ending->task);
            ending->step = ENDING_DEMO_WAIT;
        }
        break;
    case ENDING_DEMO_WAIT:
        if (!find_task(TASK_DEMO)) {
            ending->step = ENDING_DEMO_RELEASE;
        }
        break;
    case ENDING_DEMO_RELEASE:
        release_list_textures(TEXTURE_RELEASE_ALL);
        request_trail_clear();
        ending->step = ENDING_DEMO_FINISH;
        break;
    case ENDING_DEMO_FINISH:
        set_ending_state(ending, ENDING_REPLAY);
        break;
    }
}
