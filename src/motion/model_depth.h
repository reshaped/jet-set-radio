#ifndef JGR_MODEL_DEPTH_H
#define JGR_MODEL_DEPTH_H

#include "motion/motion.h"

typedef struct {
    int top, bottom, left, right;
} ScreenBounds;

/* draw bounds in color as one translucent strip, at a z of -1 / depth. depth
 * must not be 0 */
void draw_screen_bounds(ScreenBounds *bounds, float depth, unsigned color);
/* each draws model's tree in its bind pose through Ninja's Easy or Simple draw.
 * the bind transform ignores unit flags, and rotates by njRotateZXY. each
 * projected vertex's inverse_z is divided by -depth, the argument, before its
 * polygons are sent. depth must not be 0. every mesh must have a vertex. the
 * original counts them down from projected_count, and a count of 0 wraps */
void draw_easy_model_depth(Model *model, float depth);
void draw_simple_model_depth(Model *model, float depth);

#endif
