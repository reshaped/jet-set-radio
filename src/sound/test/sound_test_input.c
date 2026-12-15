#include "sound/sound_test.h"
#include "input/input.h"

enum { TEST_PAD = 2 }; /* the third controller, in port C */

/* the test browses MUSIC_STOP through TEST_MUSIC_LAST, the IDs before
 * MUSIC_RESULT_INTRO, and wraps at either end */
enum {
    TEST_MUSIC_END = 74,
    TEST_MUSIC_LAST = TEST_MUSIC_END - 1,
    TEST_MUSIC_COUNT = TEST_MUSIC_END - MUSIC_STOP
};

enum { TEST_MUSIC_JUMP = 10 };

int enter_sound_test(SoundTest *test)
{
    test->music_id = test->sound->music_id;
    return TEST_BROWSE;
}

int browse_sound_test(SoundTest *test)
{
    int state = TEST_BROWSE;
    if ((buttons[TEST_PAD].held & PAD_A) &&
        (buttons[TEST_PAD].pressed & PAD_UP)) {
        test->music_id += TEST_MUSIC_JUMP;
    } else if ((buttons[TEST_PAD].held & PAD_A) &&
               (buttons[TEST_PAD].pressed & PAD_DOWN)) {
        test->music_id -= TEST_MUSIC_JUMP;
    } else if (buttons[TEST_PAD].pressed & PAD_UP) {
        ++test->music_id;
    } else if (buttons[TEST_PAD].pressed & PAD_DOWN) {
        --test->music_id;
    } else if (buttons[TEST_PAD].pressed & PAD_X) {
        test->play_ticks = 0;
        select_music(test->music_id);
    } else if (buttons[TEST_PAD].pressed & PAD_Y) {
        reset_effects();
    } else if (buttons[TEST_PAD].pressed & PAD_B) {
        state = TEST_EXIT;
    }
#ifdef NONMATCHING
    /* the GCC port wraps music_id on every tick */
    if (test->music_id < MUSIC_STOP) {
        test->music_id = TEST_MUSIC_END - (MUSIC_STOP - test->music_id);
    } else if (test->music_id > TEST_MUSIC_LAST) {
        test->music_id -= TEST_MUSIC_COUNT;
    }
#else
    /* @bug the original wraps music_id only on a tick without any of the
     * presses above. until then an X press selects the ID outside the range.
     * for an ID below MUSIC_STOP, the driver then reads an entry before
     * music_entries */
    else if (test->music_id < MUSIC_STOP) {
        test->music_id = TEST_MUSIC_END - (MUSIC_STOP - test->music_id);
    } else if (test->music_id > TEST_MUSIC_LAST) {
        test->music_id -= TEST_MUSIC_COUNT;
    }
#endif
    return state;
}

int leave_sound_test(SoundTest *test)
{
    return TEST_LOCKED;
}
