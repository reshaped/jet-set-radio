#ifndef JGR_MENU_RENDER_H
#define JGR_MENU_RENDER_H

#include "motion/motion.h"
#include "draw/ninja_state.h"
#include "motion/model_depth.h"
#include "draw/matrix.h"
#include "draw/render.h"

/* the Ninja library's NJS_VIEW, in the game's types */
typedef struct {
    float matrix[4][4];
    Vec3 position, direction;
    int roll;
    Vec3 absolute_position, absolute_direction;
    int absolute_roll;
} View;

/* the Ninja library's view and camera calls, declared with the game's types */
void njInitView(View *view);
void njSetView(View *view);

void njTranslateCameraPosition(Camera *camera, float x, float y, float z);
void njPointCameraInterest(Camera *camera, float x, float y, float z);
void njSetCameraDepth(Camera *camera, float near_clip, float far_clip);
void njCameraMotion(Camera *camera, KeyMotion *motion, float frame);

#endif
