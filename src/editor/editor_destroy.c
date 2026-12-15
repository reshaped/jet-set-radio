#include "editor/editor_menu.h"
#include "draw/texture_buffer.h"

void destroy_editor_menu(Task *task)
{
    EditorMenu *menu = (EditorMenu *)task;

    release_texture_buffers(menu->target);
}
