#ifndef JGR_PLAYER_DIGITS_H
#define JGR_PLAYER_DIGITS_H

#include "motion/vec3.h"

/* the corners of the right digit's quad and of the left's. u and v are a sheet
 * cell's corners, to which each digit adds its cell's offset */
extern Vec3 player_digit_right[4], player_digit_left[4];
extern float player_digit_u[4], player_digit_v[4];

/* draw value + 1 in color, for a value from 0 to 98, as textured quads in
 * 3D. the left digit is drawn from 10 up */
void draw_player_digits(int value, unsigned color);

#endif
