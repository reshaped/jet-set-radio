#include "sound/sound_test.h"
#include "input/input.h"

enum { TEST_PAD = 2 }; /* the third controller, in port C */

#define PRESSED(button) (buttons[TEST_PAD].pressed & (button))
#define ANY_PRESSED                                                            \
    (PRESSED(PAD_START) || PRESSED(PAD_A) || PRESSED(PAD_B) ||                 \
     PRESSED(PAD_X) || PRESSED(PAD_Y) || PRESSED(PAD_UP) ||                    \
     PRESSED(PAD_DOWN) || PRESSED(PAD_LEFT) || PRESSED(PAD_RIGHT))

#define STEP(index, button)                                                    \
    case index:                                                                \
        if (PRESSED(button)) {                                                 \
            test->step = (index) + 1;                                          \
        } else if (ANY_PRESSED) {                                              \
            test->entering = 0;                                                \
            test->step = TEST_CODE_BEGIN;                                      \
        }                                                                      \
        break

/* update_sound_test_timer restarts the test once more than 9 seconds have
 * passed since the unlock code's first A */
int check_sound_test_code(SoundTest *test)
{
    int state = TEST_LOCKED;
    switch (test->step) {
    case TEST_CODE_BEGIN:
        if (PRESSED(PAD_A)) {
            test->entering = 1;
            test->code_ticks = 0;
            test->step = TEST_CODE_BEGIN + 1;
        } else if (ANY_PRESSED) {
            test->entering = 0;
            test->step = TEST_CODE_BEGIN;
        }
        break;
        STEP(1, PAD_B);
        STEP(2, PAD_X);
        STEP(3, PAD_Y);
        STEP(4, PAD_UP);
        STEP(5, PAD_DOWN);
        STEP(6, PAD_LEFT);
        STEP(7, PAD_RIGHT);
        STEP(8, PAD_Y);
        STEP(9, PAD_A);
        STEP(10, PAD_X);
        STEP(11, PAD_B);
        STEP(12, PAD_UP);
        STEP(13, PAD_LEFT);
        STEP(14, PAD_DOWN);
        STEP(15, PAD_RIGHT);
        STEP(16, PAD_START);
    case TEST_CODE_COMPLETE:
        test->entering = 0;
        test->step = TEST_CODE_BEGIN;
        state = TEST_ENTER;
        break;
    }
    return state;
}
