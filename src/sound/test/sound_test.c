#include "sound/sound_test.h"

/* update_sound_test_timer calls this again to restart the test when the
 * unlock code times out. nothing reads driver */
void init_sound_test(Task *task)
{
    SoundTest *test = (SoundTest *)task;
    test->sound = (SoundTask *)find_task(SOUND_TASK);
    test->driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    test->state = TEST_LOCKED;
    test->step = TEST_CODE_BEGIN;
    test->music_id = test->sound->music_id;
    test->code_ticks = 0;
    test->entering = 0;
    test->playing = 0;
    test->previous_playing = 0;
    test->play_ticks = 0;
}

void destroy_sound_test(Task *task)
{
}

void update_sound_test(SoundTest *test)
{
    update_sound_test_status(test);
    update_sound_test_timer(test);
    switch (test->state) {
    case TEST_LOCKED:
        test->state = check_sound_test_code(test);
        break;
    case TEST_ENTER:
        test->state = enter_sound_test(test);
        break;
    case TEST_BROWSE:
        test->state = browse_sound_test(test);
        break;
    case TEST_EXIT:
        test->state = leave_sound_test(test);
        break;
    }
}
