#include "editor/editor_message.h"
#include "editor/editor2d.h"
#include "editor/editor_menu.h"
#include "input/input.h"

void editor_brush_exit(Editor2D *editor)
{
    if (buttons[0].pressed & PAD_LEFT) {
        editor->choice = EDITOR_YES;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    } else if (buttons[0].pressed & PAD_RIGHT) {
        editor->choice = EDITOR_NO;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    }
    if (buttons[0].pressed & PAD_A) {
        switch (editor->choice) {
        case EDITOR_YES:
            editor_set_menu_mode(EDITOR_MENU_LEAVE);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case EDITOR_NO:
            editor->mode = editor->previous_mode;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            break;
        }
    } else if (buttons[0].pressed & PAD_B) {
        if (editor->choice == EDITOR_NO) {
            editor->mode = editor->previous_mode;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else {
            editor->choice = EDITOR_NO;
        }
    }
}

#define BRUSH(task) ((Editor2D *)(task))

void draw_brush(Task *task)
{
    if (BRUSH(task)->enabled) {
        switch (BRUSH(task)->mode) {
        case BRUSH_EXIT:
            editor_draw_brush_exit(BRUSH(task));
            break;
        default:
            if (editor_zoom[BRUSH(task)->zoom] == 1.0F) {
                editor_draw_x_start();
            }
            editor_draw_brush(BRUSH(task));
            editor_draw_brush_panel(BRUSH(task));
            break;
        }
    }
}
