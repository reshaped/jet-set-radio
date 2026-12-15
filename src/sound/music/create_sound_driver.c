#include "task/factories.h"
#include "sound/stream.h"

/* the driver updates in every state of the task queue. nothing pauses the
 * music port. a playing voice track pauses while the queue is disabled or
 * paused */
Task *create_sound_driver(Task *parent, void *arg)
{
    return create_task_with_arg(
        parent, (TaskCallback)update_sound_driver, draw_sound_driver,
        (TaskInit)init_sound_driver, (TaskCallback)destroy_sound_driver,
        sizeof(SoundDriver), SOUND_DRIVER_TASK, arg,
        TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
}
