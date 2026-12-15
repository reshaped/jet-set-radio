#include <assert.h>
#include "input/input.h"
#include "sound/sound_test.h"

Buttons buttons[INPUT_PAD_COUNT];

int main(void)
{
    static const unsigned code[] = {
        PAD_A,    PAD_B,     PAD_X,    PAD_Y,     PAD_UP,   PAD_DOWN,
        PAD_LEFT, PAD_RIGHT, PAD_Y,    PAD_A,     PAD_X,    PAD_B,
        PAD_UP,   PAD_LEFT,  PAD_DOWN, PAD_RIGHT, PAD_START};
    SoundTest test = {0};
    unsigned i;

    buttons[0].pressed = PAD_A;
    assert(check_sound_test_code(&test) == TEST_LOCKED && !test.entering);
    buttons[0].pressed = 0;
    buttons[2].pressed = PAD_A;
    test.code_ticks = 42;
    assert(check_sound_test_code(&test) == TEST_LOCKED);
    assert(test.entering && !test.code_ticks);
    buttons[2].pressed = PAD_X;
    assert(check_sound_test_code(&test) == TEST_LOCKED);
    assert(!test.entering && test.step == TEST_CODE_BEGIN);

    for (i = 0; i < sizeof(code) / sizeof(code[0]); ++i) {
        buttons[2].pressed = code[i];
        assert(check_sound_test_code(&test) == TEST_LOCKED && test.entering);
    }
    /* the tick after Start opens the test */
    buttons[2].pressed = 0;
    assert(check_sound_test_code(&test) == TEST_ENTER);
    assert(!test.entering && test.step == TEST_CODE_BEGIN);
    return 0;
}
