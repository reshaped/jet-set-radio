#include "task/factories.h"
#include "event/demo_sequence.h"

Task *create_demo_sequence(Task *parent)
{
    return create_task(parent, (TaskCallback)update_demo_sequence,
                       (TaskCallback)draw_demo_sequence,
                       (TaskCallback)init_demo_sequence,
                       (TaskCallback)destroy_demo_sequence,
                       sizeof(DemoSequence), TASK_DEMO_SEQUENCE, 0);
}
