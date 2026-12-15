#ifndef JGR_MAP_INPUT_H
#define JGR_MAP_INPUT_H

#include "menu/stage_map.h"
#include "sound/playback.h"

/* search looks in (low, high] and [low2, high2), a cone split at its center.
 * the split lets the cone for left cross from 180 to -180 degrees. if search
 * returns the selection, it looks again with wide_low and wide_high2 as
 * the cone's edges. a new selection plays the cursor sound */
#define MOVE_MAP_CURSOR(map, search, low, high, low2, high2, wide_low,         \
                        wide_high2)                                            \
    do {                                                                       \
        int next = search(map, low, high, low2, high2);                        \
        if ((map)->selected == next) {                                         \
            next = search(map, wide_low, high, low2, wide_high2);              \
        }                                                                      \
        if ((map)->selected != next) {                                         \
            (map)->selected = next;                                            \
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);                                \
        }                                                                      \
    } while (0)

#endif
