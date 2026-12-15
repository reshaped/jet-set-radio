#include "editor/editor_message.h"
#include "input/input.h"
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "sound/playback.h"

static inline void select_choice(Editor3D *editor)
{
    if (buttons[0].pressed & PAD_LEFT) {
        editor->choice = EDITOR_YES;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    } else if (buttons[0].pressed & PAD_RIGHT) {
        editor->choice = EDITOR_NO;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    }
}

static inline void cancel_confirm(Editor3D *editor)
{
    switch (editor->previous_mode) {
    case EDITOR_KEYS:
        editor->mode = EDITOR_KEYS;
        break;
    case EDITOR_BLEND:
        editor->blend_index = editor->selected;
        editor_open_blend(editor);
        break;
    }
    PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
}

static inline void cancel_exit(Editor3D *editor)
{
    editor->mode = editor->previous_mode;
    PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
}

void editor_confirm(Editor3D *editor)
{
    select_choice(editor);
    if (buttons[0].pressed & PAD_A) {
        switch (editor->choice) {
        case EDITOR_YES:
            switch (editor->previous_mode) {
            case EDITOR_KEYS:
                editor_set_menu_mode(EDITOR_MENU_SIZE);
                break;
            case EDITOR_BLEND:
                editor_open_keyboard(editor);
                break;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case EDITOR_NO:
            cancel_confirm(editor);
            break;
        }
    } else if (buttons[0].pressed & PAD_B) {
        if (editor->choice == EDITOR_NO) {
            cancel_confirm(editor);
        } else {
            editor->choice = EDITOR_NO;
        }
    }
}

void editor_exit(Editor3D *editor)
{
    select_choice(editor);
    if (buttons[0].pressed & PAD_A) {
        switch (editor->choice) {
        case EDITOR_YES:
            editor_set_menu_mode(EDITOR_MENU_LEAVE);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case EDITOR_NO:
            cancel_exit(editor);
            break;
        }
    } else if (buttons[0].pressed & PAD_B) {
        if (editor->choice == EDITOR_NO) {
            cancel_exit(editor);
        } else {
            editor->choice = EDITOR_NO;
        }
    }
}
