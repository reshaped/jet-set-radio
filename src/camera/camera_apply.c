#include "camera/camera.h"

void apply_camera_request(CameraTask *task)
{
    CameraRequest *request = &task->request;
    if (request->flags & CAM_POSITION) {
        task->camera.position.x = request->camera.position.x;
        task->camera.position.y = request->camera.position.y;
        task->camera.position.z = request->camera.position.z;
        task->state = CAM_HOLD;
    }
    if (request->flags & CAM_DIRECTION) {
        task->camera.direction.x = request->camera.direction.x;
        task->camera.direction.y = request->camera.direction.y;
        task->camera.direction.z = request->camera.direction.z;
        task->state = CAM_HOLD;
    }
    if (request->flags & CAM_REPLACE) {
        task->camera = request->camera;
        task->state = CAM_HOLD;
    }
    if (request->flags & CAM_PLAY) {
        task->base_camera = request->base_camera;
        task->motion = request->motion;
        task->frame = request->frame;
        task->state = CAM_PLAY_ONCE;
    }
    if (request->flags & CAM_PING_PONG) {
        task->base_camera = request->base_camera;
        task->motion = request->motion;
        task->frame = request->frame;
        task->reverse = request->reverse;
        task->state = CAM_PLAY_PING_PONG;
    }
    if (request->flags & CAM_OFFSET) {
        task->offset.x = request->offset.x;
        task->offset.y = request->offset.y;
        task->offset.z = request->offset.z;
    }
    if (request->flags & CAM_ROTATE) {
        task->rotation.x = request->rotation.x;
        task->rotation.y = request->rotation.y;
        task->rotation.z = request->rotation.z;
    }
    request->flags = 0;
}

#if defined(JGR_EU) || defined(JGR_JP)
/* can_interpolate_camera is motion/camera_cut.inc's test, built for a
 * CameraTask. CUT_DISTANCE_SQ is the square of 30 units */
#define CUT_SOURCE CameraTask
#define CUT_DISTANCE_SQ 900.0F
#define CUT_BASE base_camera
#define CUT_CAN_INTERPOLATE can_interpolate_camera
#define CUT_EVALUATE evaluate_camera
#define CUT_TARGET camera_motion_target
#define CUT_ANGLE camera_motion_angle
#include "motion/camera_cut.inc"
#endif
