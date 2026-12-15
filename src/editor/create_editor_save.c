#include "editor/editor_save.h"
#include "task/factories.h"

Task *create_editor_save(Task *parent)
{
    return create_task(parent, update_editor_save, draw_editor_save,
                       init_editor_save, destroy_editor_save,
                       sizeof(EditorSave), TASK_EDITOR_SAVE, 0);
}
