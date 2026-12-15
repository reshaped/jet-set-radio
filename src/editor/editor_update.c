#include "input/input.h"
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "sound/playback.h"

/* common subexpression elimination is off for update_editor, the file's one
 * function */
#pragma opt_common_subs off
void update_editor(Task *task)
{
    EditorTextureLists lists = editor_letter_lists;
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);
    Editor3D *editor = (Editor3D *)task;
    int x_start;

    if (!menu) {
        return;
    }
    if (editor->texture_task && !find_task(TASK_FONT3D_TEXTURE)) {
#ifdef NONMATCHING
        if ((unsigned)editor->texture_index >= EDITOR_TEXTURE_COUNT) {
            editor->texture_task = 0;
            return;
        }
#endif
        editor->textures = lists.items[editor->texture_index];
        editor->texture_task = 0;
        editor->ready = 1;
    }
    if (editor->model_task && !find_task(TASK_FONT3D)) {
        editor->model_task = 0;
        editor->ready = 1;
        editor_center_letters(editor);
        editor_fit_letters(editor);
    }
    if (!editor->enabled) {
        return;
    }

    editor->target = menu->target;
    editor->size = menu->size;
    if (!editor->target) {
        return;
    }

    x_start = menu->x_start;
    editor->reset_requested = 0;
    editor->restore_requested = 0;
    switch (editor->mode) {
    case EDITOR_KEYS:
        editor_keyboard(editor);
        break;
    case EDITOR_BLEND:
        editor_blend(editor);
        break;
    case EDITOR_TOOLS:
        editor_latch_x_start();
        editor_tools(editor);
        break;
    case EDITOR_POSITION:
        editor_latch_x_start();
        editor_position(editor);
        break;
    case EDITOR_SCALE:
        editor_latch_x_start();
        editor_scale(editor);
        break;
    case EDITOR_ROTATE:
        editor_latch_x_start();
        editor_rotate(editor);
        break;
    case EDITOR_LENS:
        editor_latch_x_start();
        editor_lens(editor);
        break;
    case EDITOR_TEXTURE:
        editor_latch_x_start();
        editor_texture(editor);
        break;
    case EDITOR_CONFIRM:
        editor_confirm(editor);
        break;
    case EDITOR_EXIT:
        editor_exit(editor);
        break;
    }

    /* Start opens the exit dialog, unless this press latched x_start */
    if (editor->mode != EDITOR_EXIT && editor->mode != EDITOR_CONFIRM &&
        menu->x_start == x_start && (buttons[0].pressed & PAD_START)) {
        editor_open_exit(editor);
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    }
}
