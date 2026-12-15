/* a render of listed tasks into a texture, which the game never turns on.
 * nothing sets RENDER_ENABLED or adds a task to the list */
#include "task/ids.h"
#include "draw/render.h"

RenderTarget render_target = {0};
RenderTask render_tasks = {-1, 0};

int render_enabled(void)
{
    return (render_target.flags & RENDER_ENABLED) != 0;
}

int render_has_camera_task(void)
{
    RenderTask *node = &render_tasks;
    do {
        if (node->id == TASK_CAMERA) {
            return 1;
        }
        node = node->next;
    } while (node);
    return 0;
}
