#include "camera/camera_parent.h"

void set_camera_cleanup_flags(int flags)
{
    CameraParent *task = (CameraParent *)find_task(TASK_CAMERA_PARENT);
#ifdef NONMATCHING
    if (!task) {
        return;
    }
#endif
    task->cleanup_flags |= flags;
}

void init_camera_parent(Task *base)
{
    CameraParent *task = (CameraParent *)base;
    task->state = CAM_EVENT_INIT;
    task->resume_state = -1;
    task->event_id = 0;
    task->wait_frame = 0;
    task->elapsed = 0;
    task->unused_time = 0;
    task->buffer = 0;
    task->textures = 0;
    task->command = 0;
    task->delay = 0;
    task->skip_timer = 0;
    task->start_flags = 0;
    task->cleanup_flags = 0;
}
