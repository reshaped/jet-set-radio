#ifndef JGR_CAMERA_VIEW_H
#define JGR_CAMERA_VIEW_H

#include "motion/vec3.h"

/* the layout of Ninja's NJS_CAMERA, which njSetCamera takes */
typedef struct {
    Vec3 position;
    Vec3 direction;
    int roll, angle; /* angle is the field of view. both are in 1/65536 turns */
    float near_clip, far_clip;
    Vec3 lx, ly;
} Camera;

/* a copy of the camera draw_camera or apply_player_view last gave
 * njSetCamera. the draw pass, sound and enemies read the view from it */
extern Camera current_camera;

/* copy the scripted camera's pose to *out and return 1. without a scripted
 * camera, it returns 0 and leaves *out as it was */
int get_scripted_camera(Camera *out);

#endif
