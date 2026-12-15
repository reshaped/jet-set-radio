#include "sound/adx.h"
#include "timing.h"
#include "sound/sound_test.h"

/* the seconds the unlock code may take from its first A */
enum { TEST_CODE_SECONDS = 9 };

/* the test times whatever plays on streams[0], the game's music as well as
 * its own */
void update_sound_test_status(SoundTest *test)
{
    test->status = ADXT_GetStat(streams[0].handle);
    test->previous_playing = test->playing;
    switch (test->status) {
    case ADX_STOPPED:
    case ADX_ENDED:
        test->playing = 0;
        break;
    case ADX_READING_HEADER:
    case ADX_HEADER_READY:
    case ADX_PLAYING:
    case ADX_DECODED:
        test->playing = 1;
        break;
    }
}

void update_sound_test_timer(SoundTest *test)
{
    if (test->entering) {
        ++test->code_ticks;
        if (test->code_ticks > TEST_CODE_SECONDS * GAME_TICKS_PER_SECOND) {
            init_sound_test(&test->task);
        }
    }
    if (test->playing) {
        if (!test->previous_playing) {
            test->play_ticks = 0;
        } else {
            ++test->play_ticks;
        }
    }
}
