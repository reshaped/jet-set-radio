#include "editor/editor2d.h"
#include "task/factories.h"

Task *create_brush(Task *parent)
{
    return create_task(parent, update_brush, draw_brush, init_brush,
                       destroy_brush, sizeof(Editor2D), TASK_EDITOR_BRUSH, 0);
}
