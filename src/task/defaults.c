#include "task/task.h"

Task *create_camera_task(Task *parent, TaskCallback update, TaskCallback draw,
                         TaskCallback init, TaskCallback destroy, unsigned size)
{
    return create_task(parent, update, draw, init, destroy, size, TASK_CAMERA,
                       0);
}

Task *create_camera_task_with_arg(Task *parent, TaskCallback update,
                                  TaskCallback draw, TaskInit init,
                                  TaskCallback destroy, unsigned size,
                                  void *arg)
{
    return create_task_with_arg(parent, update, draw, init, destroy, size,
                                TASK_CAMERA, arg, 0);
}

Task *create_busy_camera_task(Task *parent, TaskCallback update,
                              TaskCallback draw, TaskCallback init,
                              TaskCallback destroy, unsigned size)
{
    return create_task(parent, update, draw, init, destroy, size,
                       TASK_BUSY_CAMERA, TASK_WHEN_BUSY);
}
