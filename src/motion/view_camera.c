/* apply_view_camera sets *out to view's shot, a camera placed relative to
 * position and rotation. a fixed shot takes a stored camera there. an
 * animated one samples its motion there at *frame, then steps *frame by
 * MOTION_STEP. past the motion's end, *frame wraps under VIEW_LOOP, and
 * otherwise holds at the last frame. VIEW_AIM_AT_TARGET turns the shot to
 * look at target. a view of any other type gives *fallback, and a null out
 * does nothing */
#include "timing.h"
#include "camera/view_commands.h"
#include "draw/matrix.h"
#include "motion/camera.h"
#include "archives/relocate.h"

enum {
    VIEW_TRANSLATE = 2,
    VIEW_ROTATE_X = 4,
    VIEW_ROTATE_Y = 8,
    VIEW_ROTATE_Z = 16,
    VIEW_AIM_AT_TARGET = 32,
    VIEW_LOOP = 64
};

void apply_view_camera(Camera *out, Camera *fallback, ViewCamera *view,
                       Vec3 *position, Angles *rotation, Vec3 *target,
                       float *frame)
{
    Camera sample;
    Vec3 origin, direction;
    if (!out) {
        return;
    }
    if (view->type != VIEW_CAMERA_FIXED && view->type != VIEW_CAMERA_ANIMATED) {
        *out = *fallback;
        return;
    }
    /* nothing pops this matrix. apply_view_camera returns with Ninja's matrix
     * stack one deeper, and the transform of position and rotation current */
    njPushMatrixEx();
    njUnitMatrix(0);
    if (position && (view->flags & VIEW_TRANSLATE)) {
        njTranslateEx(position);
    }
    if (rotation) {
        if (view->flags & VIEW_ROTATE_X) {
            rotate_x(rotation->x);
        }
        if (view->flags & VIEW_ROTATE_Z) {
            rotate_z(rotation->z);
        }
        if (view->flags & VIEW_ROTATE_Y) {
            rotate_y(rotation->y);
        }
    }
    if (view->type == VIEW_CAMERA_FIXED) {
        Camera *camera = view->data;
        transform_point(&camera->position, &origin);
        transform_vector(&camera->direction, &direction);
        if (view->flags & VIEW_AIM_AT_TARGET) {
            direction.x = target->x - origin.x;
            direction.y = target->y - origin.y;
            direction.z = target->z - origin.z;
            njUnitVector(&direction);
        }
        *out = *camera;
        out->position.x = origin.x;
        out->position.y = origin.y;
        out->position.z = origin.z;
        out->direction.x = direction.x;
        out->direction.y = direction.y;
        out->direction.z = direction.z;
    } else {
        KeyAsset *key = view->data;
        sample_camera(key->data, key->motion, &sample, *frame);
        *out = sample;
        if (view->flags & VIEW_AIM_AT_TARGET) {
            direction.x = target->x - sample.position.x;
            direction.y = target->y - sample.position.y;
            direction.z = target->z - sample.position.z;
            njUnitVector(&direction);
            out->direction.x = direction.x;
            out->direction.y = direction.y;
            out->direction.z = direction.z;
        }
        *frame += MOTION_STEP;
        if (*frame >= key->motion->frames) {
            if (view->flags & VIEW_LOOP) {
                *frame -= key->motion->frames;
            } else {
                *frame = key->motion->frames - 1;
            }
        }
    }
}
