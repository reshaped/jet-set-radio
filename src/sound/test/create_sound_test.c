#include "task/factories.h"
#include "sound/sound_test.h"

Task *create_sound_test(Task *parent)
{
    return create_task(parent, (TaskCallback)update_sound_test,
                       (TaskCallback)draw_sound_test, init_sound_test,
                       destroy_sound_test, sizeof(SoundTest), TASK_SOUND_TEST,
                       TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
}
