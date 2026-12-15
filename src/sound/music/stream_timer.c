#include "sound/stream.h"
#include "input/input.h"

#define PRESSED(pad, button) (buttons[pad].pressed & (button))
#define ANY_PRESSED(pad)                                                       \
    (PRESSED(pad, PAD_UP) || PRESSED(pad, PAD_DOWN) ||                         \
     PRESSED(pad, PAD_LEFT) || PRESSED(pad, PAD_RIGHT) ||                      \
     PRESSED(pad, PAD_A) || PRESSED(pad, PAD_B) || PRESSED(pad, PAD_X) ||      \
     PRESSED(pad, PAD_Y) || PRESSED(pad, PAD_START))

void advance_stream_timer(SoundDriver *driver)
{
    unsigned step;
    ++driver->ticks;
    step = ++driver->stirred_step;
    driver->stirred_step = step % STREAM_CLOCK_STEPS;
}

void adjust_stream_timer(SoundDriver *driver)
{
    if (ANY_PRESSED(0) || ANY_PRESSED(1) || ANY_PRESSED(2) || ANY_PRESSED(3)) {
        driver->stirred_step += driver->ticks % STREAM_CLOCK_STEPS;
    }
}
