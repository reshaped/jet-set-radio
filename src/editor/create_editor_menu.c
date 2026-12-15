#include "editor/editor_menu.h"
#include "task/factories.h"

Task *create_editor_menu(Task *parent)
{
    return create_task(parent, update_editor_menu, draw_editor_menu,
                       init_editor_menu, destroy_editor_menu,
                       sizeof(EditorMenu), TASK_EDITOR, 0);
}
