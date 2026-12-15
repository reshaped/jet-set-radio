/* initialized data of two owners, which the image holds together. stage 5 owns
 * the motion tasks. the display task owns the upper bound and the overlay's
 * rectangle */
#include "task/task.h"
#include "motion/model_depth.h"

/* the task playing each of stage 5's two motion tracks, null while none is */
Task *stage5_motion_tasks[2] = {0};
/* the clamp's upper bound, packed ARGB. the lower is display.c's */
unsigned display_high_color_clamp = 0xffffffff;

/* the overlay's top, bottom, left and right: the 640 by 480 screen */
ScreenBounds display_overlay_bounds = {0, 480, 0, 640};
/* a zero word the image holds here, which nothing reads */
int display_overlay_reserved[1] = {0};
