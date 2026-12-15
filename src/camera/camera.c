#include "camera/camera.h"
#include "camera/camera_parent.h"

#ifdef NONMATCHING
static void update_camera_cb(Task *task)
{
    update_camera((CameraTask *)task);
}
static void draw_camera_cb(Task *task)
{
    draw_camera((CameraTask *)task);
}
static void init_camera_cb(Task *task)
{
    init_camera((CameraTask *)task);
}
#endif

int get_scripted_camera(Camera *out)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (!task) {
        return 0;
    }
    *out = task->camera;
    return 1;
}

void ensure_camera(void)
{
    if (!find_task(CAMERA_TASK)) {
#ifdef NONMATCHING
        create_busy_camera_task(find_task(camera_parent_id()), update_camera_cb,
                                draw_camera_cb, init_camera_cb, destroy_camera,
                                sizeof(CameraTask));
#else
        create_busy_camera_task(
            find_task(camera_parent_id()), (TaskCallback)update_camera,
            (TaskCallback)draw_camera, (TaskCallback)init_camera,
            destroy_camera, sizeof(CameraTask));
#endif
    }
}

void create_camera(Task *parent)
{
    if (!find_task(CAMERA_TASK)) {
#ifdef NONMATCHING
        create_busy_camera_task(parent, update_camera_cb, draw_camera_cb,
                                init_camera_cb, destroy_camera,
                                sizeof(CameraTask));
#else
        create_busy_camera_task(
            parent, (TaskCallback)update_camera, (TaskCallback)draw_camera,
            (TaskCallback)init_camera, destroy_camera, sizeof(CameraTask));
#endif
    }
}
