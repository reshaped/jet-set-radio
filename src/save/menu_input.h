#ifndef JGR_SAVE_MENU_INPUT_H
#define JGR_SAVE_MENU_INPUT_H

#include "runtime.h"
#include "motion/angles.h"
#include "save/scene.h"
#include "save/settings.h"
#include "motion/motion.h"
#include "task/pool.h"
#include "vmu/lcd.h"
#include "sound/playback.h"
#include "input/input.h"

/* each is true on the update that the d-pad's button for its direction goes
 * down. it is also true on the update that the stick enters the direction.
 * angle and length are the stick's current values, and last_angle and
 * last_length its values on the caller's last update. the stick lies in a
 * direction while it is off center and within 30 degrees of it. it enters
 * the direction unless it lay within 60 degrees of it on the last update */
/* @bug MENU_RIGHT tests the last sine with < 0.5, where the mirror of
 * MENU_LEFT's test is < -0.5. the stick enters right only from rest or from
 * within 60 degrees of left, so a stick rolled to right from up or down is
 * ignored */
#define MENU_RIGHT(angle, length, last_angle, last_length)                     \
    ((!(njSin(last_angle) < 0.5F && (last_length) > 0) &&                      \
      njSin(angle) < -0.5F && fabsf(njCos(angle)) < 0.5F && (length) > 0) ||   \
     (buttons[0].pressed & PAD_RIGHT))

/* the cosine test leaves no sine between -0.5 and 0.5. so angle's sine passes
 * > -0.5 just where it would pass > 0.5 */
#define MENU_LEFT(angle, length, last_angle, last_length)                      \
    ((!(njSin(last_angle) > 0.5F && (last_length) > 0) &&                      \
      njSin(angle) > -0.5F && fabsf(njCos(angle)) < 0.5F && (length) > 0) ||   \
     (buttons[0].pressed & PAD_LEFT))

/* the stick enters up only from rest or from within 60 degrees of down, and
 * down only from rest or from within 60 degrees of up */
#define MENU_UP(angle, length, last_angle, last_length)                        \
    ((!(njCos(last_angle) > -0.5F && (last_length) > 0) &&                     \
      njCos(angle) > 0.5F && fabsf(njSin(angle)) < 0.5F && (length) > 0) ||    \
     (buttons[0].pressed & PAD_UP))

#define MENU_DOWN(angle, length, last_angle, last_length)                      \
    ((!(njCos(last_angle) < 0.5F && (last_length) > 0) &&                      \
      njCos(angle) < -0.5F && fabsf(njSin(angle)) < 0.5F && (length) > 0) ||   \
     (buttons[0].pressed & PAD_DOWN))

static inline void switch_slot(SaveTask *save)
{
    if (save->slots[0] == SELECTED) {
        if (save->slots[1] == AVAILABLE) {
            save->slots[0] = AVAILABLE;
            save->slots[1] = SELECTED;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if (save->slots[1] == SELECTED) {
        if (save->slots[0] == AVAILABLE) {
            save->slots[0] = SELECTED;
            save->slots[1] = AVAILABLE;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    }
}

#endif
