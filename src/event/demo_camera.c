#include "timing.h"
#include "task/demo_capture.h"
#include "draw/ninja_state.h"
#include "event/demo_sequence.h"

void njCameraMotion(Camera *camera, DemoMotion *motion, float frame);

#if defined(JGR_JP) || defined(JGR_EU)
/* 0 when the camera cuts between the key at frame and the next. at a cut,
 * draw_demo_camera shows the nearer key rather than blend the two */
int can_interpolate_demo_camera(DemoCamera *camera, float frame);
#endif

int demo_item_done(float frame, DemoItem *item)
{
    if (!item->motion) {
        return 1;
    }
    if (frame < item->motion->frames + -MOTION_STEP) {
        return 0;
    }
    return 1;
}

TextureList *get_demo_textures(DemoItem *item)
{
    if (item->flags & DEMO_ITEM_CAPTURE_A) {
        return capture_a;
    }
    if (item->flags & DEMO_ITEM_CAPTURE_B) {
        return capture_b;
    }
    if (item->flags & DEMO_ITEM_CAPTURE_C) {
        return capture_c;
    }
    for (;;) {
    }
}

void draw_demo_group(DemoGroup *group, float frame)
{
    draw_demo_camera(group->camera, frame);
    draw_demo_items(group->items, group->lights, frame);
}

void draw_demo_camera(DemoCamera *camera, float frame)
{
    if (camera->motion && frame >= camera->motion->frames + -MOTION_STEP) {
#ifdef NONMATCHING
        if (camera->motion->frames <= 0) {
            frame = 0.0F;
        } else if (camera->flags & DEMO_CAMERA_LOOP) {
            int index = (int)floorf(frame);
            float fraction = njFraction(frame);
            frame = (float)(index % camera->motion->frames);
            frame += fraction;
        } else {
            frame = camera->motion->frames + -MOTION_STEP;
        }
#else
        if (camera->flags & DEMO_CAMERA_LOOP) {
            int index = (int)floorf(frame);
            float fraction = njFraction(frame);
            frame = (int)(index % camera->motion->frames);
            frame += fraction;
        } else {
            frame = camera->motion->frames + -MOTION_STEP;
        }
#endif
    }
#if defined(JGR_JP) || defined(JGR_EU)
    if (!can_interpolate_demo_camera(camera, frame)) {
        frame = (int)(frame + 0.5F);
    }
#endif
    if (camera->motion) {
        njCameraMotion(camera->camera, camera->motion, frame);
    } else {
        njSetCamera(camera->camera);
    }
}

int demo_camera_done(float frame, DemoCamera *camera)
{
    if (!camera->motion) {
        return 1;
    }
    if (frame < camera->motion->frames + -MOTION_STEP) {
        return 0;
    }
    return 1;
}

#if defined(JGR_JP) || defined(JGR_EU)
#define CUT_SOURCE DemoCamera
#define CUT_DISTANCE_SQ 100.0F
#define CUT_BASE camera
#define CUT_CAN_INTERPOLATE can_interpolate_demo_camera
#define CUT_EVALUATE evaluate_demo_camera
#define CUT_TARGET demo_camera_target
#define CUT_ANGLE demo_camera_angle
#define COPY_CAMERA_EVALUATOR
#include "motion/camera_cut.inc"
#endif
