#include "editor/editor3d.h"
#include "editor/editor_menu.h"

#define LETTERING(task) ((Editor3D *)(task))

void draw_editor(Task *task)
{
    if (!LETTERING(task)->enabled) {
        return;
    }
    switch (LETTERING(task)->mode) {
    case EDITOR_KEYS:
        editor_draw_keyboard(LETTERING(task));
        break;
    case EDITOR_BLEND:
        editor_draw_blend(LETTERING(task));
        break;
    case EDITOR_TOOLS:
    case EDITOR_POSITION:
    case EDITOR_SCALE:
    case EDITOR_ROTATE:
    case EDITOR_LENS:
    case EDITOR_TEXTURE:
        editor_draw_x_start();
        editor_draw_tools(LETTERING(task));
        break;
    case EDITOR_CONFIRM:
        editor_draw_confirm(LETTERING(task));
        break;
    case EDITOR_EXIT:
        editor_draw_exit(LETTERING(task));
        break;
    }
}
