#pragma opt_common_subs off
#include "camera/camera_parent.h"
#include "task/factories.h"

/* TASK_WHEN_BUSY keeps the parent updating through the busy state its event
 * requests */
Task *create_camera_parent(Task *parent)
{
    Task *task = find_task(TASK_CAMERA_PARENT);
    if (task) {
        return 0;
    }
    return create_task(parent, update_camera_parent, draw_camera_parent,
                       init_camera_parent, destroy_camera_parent,
                       sizeof(CameraParent), TASK_CAMERA_PARENT,
                       TASK_WHEN_BUSY);
}
