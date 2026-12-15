#include "draw/ninja_state.h"
#include "camera/camera.h"

void init_camera(CameraTask *task)
{
    task->state = CAM_INIT;
    task->base_camera = 0;
    task->motion = 0;
    task->frame = 0;
    task->reverse = 0;
    njInitCamera(&task->camera);
    task->offset.x = 0;
    task->offset.y = 0;
    task->offset.z = 0;
    task->rotation.x = 0;
    task->rotation.y = 0;
    task->rotation.z = 0;
    task->request.flags = 0;
}
