#include "input/input.h"
#include "editor/editor_menu.h"
#include "sound/playback.h"
#include "graffiti/graffiti_reader.h"

void editor_choose_mode(EditorMenu *menu)
{
    if ((buttons[0].pressed & PAD_LEFT) || editor_stick_press(PAD_LEFT)) {
        if (menu->selection > EDITOR_BROWSE_FILES) {
            menu->selection--;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if ((buttons[0].pressed & PAD_RIGHT) ||
               editor_stick_press(PAD_RIGHT)) {
        if (menu->selection < EDITOR_NEW_TAG) {
            menu->selection++;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    }

    if (buttons[0].pressed & PAD_A) {
        switch (menu->selection) {
        case EDITOR_BROWSE_FILES:
            editor_open_files(menu);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case EDITOR_NEW_TAG:
            editor_open_sizes(menu);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        }
    } else if ((buttons[0].pressed & PAD_B) ||
               (buttons[0].pressed & PAD_START)) {
        editor_set_menu_mode(EDITOR_MENU_LEAVE);
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    }
}

void editor_choose_size(EditorMenu *menu)
{
    if (buttons[0].pressed & PAD_LEFT) {
        if (menu->size_choice > 0) {
            menu->size_choice--;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if (buttons[0].pressed & PAD_RIGHT) {
        if (menu->size_choice < GRAFFITI_SIZES - 1) {
            menu->size_choice++;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    }

    if (buttons[0].pressed & PAD_A) {
        menu->size = menu->size_choice;
        editor_start_canvas(menu);
        PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
    } else if (buttons[0].pressed & PAD_B) {
        editor_open_menu(menu);
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    } else if (buttons[0].pressed & PAD_START) {
        editor_set_menu_mode(EDITOR_MENU_LEAVE);
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    }
}

void draw_editor_menu(Task *task)
{
    EditorMenu *menu = (EditorMenu *)task;

    if (menu->draw) {
        menu->draw(menu);
    }
}
