#include "editor/editor3d.h"
#include "task/factories.h"

Task *create_editor(Task *parent)
{
    return create_task(parent, update_editor, draw_editor, init_editor,
                       destroy_editor, sizeof(Editor3D), TASK_EDITOR_CANVAS, 0);
}
