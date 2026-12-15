#ifndef JGR_TIMING_H
#define JGR_TIMING_H

/* a tick is one update of the game. main's flips pace the ticks two vertical
 * blanks apart: 30 a second, or 25 in PAL50. MOTION_STEP is one tick in
 * thirtieths of a second, the unit of a motion's frame numbers */
#ifdef JGR_PAL50
#define GAME_TICKS_PER_SECOND 25
#define MOTION_STEP 1.2F
#else
#define GAME_TICKS_PER_SECOND 30
#define MOTION_STEP 1.0F
#endif

/* a duration in thirtieths of a second, as ticks. an integer duration rounds
 * down, so FRAMES(1) is 0 in PAL50 */
#define FRAMES(frames) ((frames) * GAME_TICKS_PER_SECOND / 30)

/* a speed in km/h, as decimetres a tick */
#define SPEED_KMH(kmh) ((kmh) * 10.0F / (3.6F * GAME_TICKS_PER_SECOND))

#endif
