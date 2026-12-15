#include "enemy/helicopter/effect.h"

/* the ring fades out from its frame RING_FADE_FRAME, over RING_FADE_TICKS
 * ticks */
#define RING_FADE_FRAME 17
#define RING_FADE_TICKS 13

#pragma opt_common_subs off

void animate_helicopter_effect(HelicopterEffect *e)
{
    if ((e->flags & HELICOPTER_EFFECT_FLASH) &&
        advance_motion(e->flash_motion, &e->flash_frame, 1, MOTION_CLAMP)) {
        e->flags &= ~HELICOPTER_EFFECT_FLASH;
    }
    if (advance_motion(e->ring_motion, &e->ring_frame, 1, MOTION_CLAMP)) {
        e->flags &= ~HELICOPTER_EFFECT_RING;
    }
    if (e->ring_frame >= RING_FADE_FRAME) {
        e->alpha -= 1.0F / RING_FADE_TICKS;
    }
}
