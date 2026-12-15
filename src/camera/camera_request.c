#include "motion/angles.h"
#include "camera/camera.h"

void request_camera_position(float x, float y, float z)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        CameraRequest *request = &task->request;
        request->flags |= CAM_POSITION;
        request->camera.position.x = x;
        request->camera.position.y = y;
        request->camera.position.z = z;
    }
}

void request_camera_direction(float x, float y, float z)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        CameraRequest *request = &task->request;
        request->flags |= CAM_DIRECTION;
        request->camera.direction.x = x;
        request->camera.direction.y = y;
        request->camera.direction.z = z;
    }
}

void request_camera_settings(Camera *camera)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        CameraRequest *request = &task->request;
        request->flags |= CAM_REPLACE;
        request->camera = *camera;
    }
}

void request_camera_motion(Camera *camera, CameraMotion *motion)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        CameraRequest *request = &task->request;
        request->flags |= CAM_PLAY;
        request->base_camera = camera;
        request->motion = motion;
        request->camera = *camera;
        request->frame = 0;
    }
}

void request_camera_ping_pong(Camera *camera, CameraMotion *motion)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        CameraRequest *request = &task->request;
        request->flags |= CAM_PING_PONG;
        request->base_camera = camera;
        request->motion = motion;
        request->camera = *camera;
        request->frame = 0;
        request->reverse = 0;
    }
}

void request_camera_offset(float x, float y, float z)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        CameraRequest *request = &task->request;
        request->flags |= CAM_OFFSET;
        request->offset.x = x;
        request->offset.y = y;
        request->offset.z = z;
    }
}

void request_camera_rotation(float x, float y, float z)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        CameraRequest *request = &task->request;
        request->flags |= CAM_ROTATE;
        request->rotation.x = x * (float)ANGLE_FULL_TURN / DEGREES_PER_TURN;
        request->rotation.y = y * (float)ANGLE_FULL_TURN / DEGREES_PER_TURN;
        request->rotation.z = z * (float)ANGLE_FULL_TURN / DEGREES_PER_TURN;
    }
}
