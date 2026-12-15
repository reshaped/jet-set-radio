#include "timing.h"
#include "event/demo_caption.h"
#include "draw/fade.h"

void fade_in_demo(void)
{
    if (!fade_active()) {
        fade_screen(0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
    }
}
