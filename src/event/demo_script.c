#include "event/demo_sequence.h"
#include "archives/buffers.h"
#include "task/transition.h"
#include "archives/requests.h"

void play_next_demo(int id)
{
    TransitionStep script[] = {{LOAD_DEMO, -1}, {TRANSITION_END, 0}};
    script[0].value = id;
    set_queued_demo(id);
    CREATE_TRANSITION(find_task(TASK_SCENE), script);
}

void init_demo_sequence(DemoSequence *demo)
{
    demo->state = DEMO_COVER;
    demo->data = (DemoData *)demo_buffer;
    demo->id = queued_demo();
    demo->group = 0;
    demo->timer = 0;
    demo->selected = 1;
    demo->loading = 0;
    demo->ending = 0;
    demo->mask = 0;
}
