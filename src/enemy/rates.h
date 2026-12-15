#ifndef JGR_ENEMY_RATES_H
#define JGR_ENEMY_RATES_H

#include "timing.h"

/* km/h as decimetres a tick. KMH rounds to decimetres a second before it
 * divides by the tick rate. SPEED_KMH divides once, so the two can differ in
 * the last bit. at 30 ticks a second, KMH(30) is 2.7777779F and
 * SPEED_KMH(30) is 2.7777777F */
#define KMH(kmh) ((float)(kmh) * 1000.0F / 360.0F / GAME_TICKS_PER_SECOND)
/* an acceleration of kmh km/h a second, as decimetres a tick added each
 * tick */
#define KMH_PER_SEC(kmh) (KMH(kmh) / GAME_TICKS_PER_SECOND)

#endif
