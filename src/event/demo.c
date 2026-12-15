#include "task/factories.h"
#include "task/demo.h"

enum DemoState { DEMO_START = 0, DEMO_WAIT = 1, DEMO_DELETE = 2 };

typedef struct {
    Task task;
    int state;
} DemoTask;

void update_demo(DemoTask *);
void draw_demo(Task *);
void init_demo(DemoTask *);
void destroy_demo(Task *);

Task *play_demo(Task *parent)
{
    return create_task(parent, (TaskCallback)update_demo, draw_demo,
                       (TaskCallback)init_demo, destroy_demo, sizeof(DemoTask),
                       TASK_DEMO, 0);
}

void init_demo(DemoTask *demo)
{
    demo->state = DEMO_START;
}

void update_demo(DemoTask *demo)
{
    switch (demo->state) {
    case DEMO_START:
        create_demo_sequence(&demo->task);
        demo->state = DEMO_WAIT;
        break;
    case DEMO_WAIT:
        if (!demo_playing()) {
            demo->state = DEMO_DELETE;
        }
        break;
    case DEMO_DELETE:
        delete_task(&demo->task);
        break;
    }
}

void draw_demo(Task *task)
{
}

void destroy_demo(Task *task)
{
}
