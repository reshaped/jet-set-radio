#include "input/input.h"
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "sound/playback.h"

void editor_open_tools(Editor3D *editor);

static inline void switch_to_brush(Editor3D *editor)
{
    editor_capture(editor);
    editor_set_menu_mode(EDITOR_MENU_BRUSH);
    PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
}

static inline void finish_letter_edit(Editor3D *editor)
{
    editor_capture(editor);
    editor_set_menu_mode(EDITOR_MENU_SAVE_LETTERS);
    play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE, GARAGE_SOUND_SAVE, -1);
}

static inline void back_to_blend(Editor3D *editor)
{
    editor_open_blend(editor);
    PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
}

/* common subexpression elimination is off from here to the file's end, for
 * editor_tools, editor_lens_controls and editor_texture_controls */
#pragma opt_common_subs off
static inline void remember_rotation(Editor3D *editor, Angles *rotation)
{
    editor->saved_rotation.x = rotation->x;
    editor->saved_rotation.y = rotation->y;
    editor->saved_rotation.z = rotation->z;
}

void editor_tools(Editor3D *editor)
{
    int previous = editor->cursor;
    int cursor;

    if ((buttons[0].pressed & PAD_LEFT) || editor_direction_repeats(PAD_LEFT)) {
        cursor = editor->cursor;
        if (cursor > TOOL_MOVE && cursor <= TOOL_SAVE) {
            editor->cursor = cursor - 1;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (cursor > TOOL_WORD && cursor < TOOL_RESET) {
            editor->cursor--;
            if (editor->cursor == TOOL_ALL_ROTATIONS &&
                editor->mode != EDITOR_ROTATE) {
                editor->cursor--;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (cursor == TOOL_RESET) {
            /* TOOL_ALL_ROTATIONS is TOOL_FIRST_LETTER - 1, so this is the last
             * letter */
            editor->cursor = editor->count + TOOL_ALL_ROTATIONS;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if ((buttons[0].pressed & PAD_RIGHT) ||
               editor_direction_repeats(PAD_RIGHT)) {
        if (editor->cursor < TOOL_SAVE) {
            editor->cursor++;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (editor->cursor >= TOOL_WORD && editor->cursor < TOOL_RESET) {
            if ((unsigned)editor->cursor < editor->count + TOOL_ALL_ROTATIONS) {
                editor->cursor++;
                if (editor->cursor == TOOL_ALL_ROTATIONS &&
                    editor->mode != EDITOR_ROTATE) {
                    editor->cursor++;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            } else {
                editor->cursor = TOOL_RESET;
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            }
        }
    }

    /* landing on TOOL_WORD, TOOL_ALL_ROTATIONS or a letter saves the position,
     * scale or rotation the open panel adjusts there. Y has the panel put it
     * back */
    switch (editor->cursor) {
    case TOOL_MOVE:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_SCALE:
        set_tool_cursor(editor, TOOL_SCALE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_ROTATE:
        set_tool_cursor(editor, TOOL_ROTATE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_LENS:
        set_tool_cursor(editor, TOOL_LENS_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_TEXTURE:
        set_tool_cursor(editor, TOOL_TEXTURE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_BRUSH:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_WIDE);
        break;
    case TOOL_BACK:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_MEDIUM);
        break;
    case TOOL_SAVE:
        set_tool_cursor(editor, BUTTON_PITCH, 0, EDITOR_CURSOR_MEDIUM);
        break;
    case TOOL_WORD:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_HIDDEN);
        editor->selected = editor->count;
        if (editor->cursor != previous) {
            switch (editor->mode) {
            case EDITOR_POSITION:
                editor->saved_position = editor->position;
                break;
            case EDITOR_SCALE:
                editor->saved_scale = editor->scale;
                break;
            case EDITOR_ROTATE:
                editor->saved_rotation.x = editor->rotation.x;
                editor->saved_rotation.y = editor->rotation.y;
                editor->saved_rotation.z = editor->rotation.z;
                break;
            }
        }
        break;
    case TOOL_ALL_ROTATIONS:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_HIDDEN);
        editor->selected = EDITOR_ROTATE_LETTERS;
        if (editor->cursor != previous) {
            /* @bug a tag with letters saves letters[1]'s rotation, even with
             * only one letter. editor_rotate's @bug says what Y then does */
            if (editor->count) {
                EditorLetter *letter = &editor->letters[1];
                remember_rotation(editor, &letter->rotation);
            } else {
                editor->saved_rotation.x = editor->rotation.x;
                editor->saved_rotation.y = editor->rotation.y;
                editor->saved_rotation.z = editor->rotation.z;
            }
        }
        break;
    case TOOL_RESET:
        set_tool_cursor(editor, BUTTON_PITCH, RESET_Y, EDITOR_CURSOR_MEDIUM);
        editor->selected = EDITOR_NO_SELECTION;
        break;
    default:
        editor->cursor_width = EDITOR_CURSOR_HIDDEN;
        if (editor->cursor >= TOOL_FIRST_LETTER &&
            editor->cursor < TOOL_RESET) {
            editor->selected = editor->cursor - TOOL_FIRST_LETTER;
            if (editor->cursor != previous) {
                EditorLetter *letter =
                    editor_letter_at(editor, editor->selected, 0);
                switch (editor->mode) {
                case EDITOR_POSITION:
                    editor->saved_position = letter->position;
                    break;
                case EDITOR_SCALE:
                    editor->saved_scale = letter->scale;
                    break;
                case EDITOR_ROTATE:
                    remember_rotation(editor, &letter->rotation);
                    break;
                }
            }
        }
        break;
    }

    if (buttons[0].pressed & PAD_A) {
        cursor = editor->cursor;
        switch (cursor) {
        case TOOL_MOVE:
            if (editor->mode != EDITOR_POSITION) {
                editor_open_position(editor);
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                return;
            }
            break;
        case TOOL_SCALE:
            if (editor->mode != EDITOR_SCALE) {
                editor_open_scale(editor);
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                return;
            }
            break;
        case TOOL_ROTATE:
            if (editor->mode != EDITOR_ROTATE) {
                editor_open_rotation(editor);
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                return;
            }
            break;
        case TOOL_LENS:
            editor_open_lens(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case TOOL_TEXTURE:
            editor_open_texture(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case TOOL_BRUSH:
            switch_to_brush(editor);
            return;
        case TOOL_BACK:
            back_to_blend(editor);
            return;
        case TOOL_SAVE:
            finish_letter_edit(editor);
            return;
        case TOOL_RESET:
            editor->selected = editor->count;
            editor->reset_requested = 1;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        default:
            if (cursor >= TOOL_WORD && editor_return_to_tools(editor)) {
                return;
            }
            break;
        }
    } else if (buttons[0].pressed & PAD_B) {
        cursor = editor->cursor;
        if (cursor == TOOL_BACK) {
            back_to_blend(editor);
            return;
        } else if (cursor >= TOOL_WORD) {
            if (editor_return_to_tools(editor)) {
                return;
            }
        } else {
            editor->cursor = TOOL_BACK;
        }
    }
    if (buttons[0].pressed & PAD_Y) {
        editor->restore_requested = 1;
    }
}

/* the toolbar branches here and in editor_texture_controls never run. the
 * lens and texture panels open with the cursor on a preset. no input here
 * moves it onto the toolbar */
void editor_lens_controls(Editor3D *editor)
{
    int cursor;

    if ((buttons[0].pressed & PAD_LEFT) || editor_direction_repeats(PAD_LEFT)) {
        cursor = editor->cursor;
        if (cursor > TOOL_MOVE && cursor <= TOOL_SAVE) {
            editor->cursor = cursor - 1;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (cursor == TOOL_RESET) {
            editor->cursor = TOOL_LAST_LENS;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (cursor > TOOL_FIRST_PRESET &&
                   editor->cursor < TOOL_LENS_END) {
            editor->cursor--;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if ((buttons[0].pressed & PAD_RIGHT) ||
               editor_direction_repeats(PAD_RIGHT)) {
        if (editor->cursor < TOOL_SAVE) {
            editor->cursor++;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (editor->cursor >= TOOL_FIRST_PRESET &&
                   editor->cursor < TOOL_LAST_LENS) {
            editor->cursor++;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (editor->cursor == TOOL_LAST_LENS) {
            editor->cursor = TOOL_RESET;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    }

    cursor = editor->cursor;
    switch (cursor) {
    case TOOL_MOVE:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_SCALE:
        set_tool_cursor(editor, TOOL_SCALE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_ROTATE:
        set_tool_cursor(editor, TOOL_ROTATE_X, 0, EDITOR_CURSOR_SMALL);
        editor_open_rotation(editor);
        break;
    case TOOL_LENS:
        set_tool_cursor(editor, TOOL_LENS_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_TEXTURE:
        set_tool_cursor(editor, TOOL_TEXTURE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_BRUSH:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_WIDE);
        break;
    case TOOL_BACK:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_MEDIUM);
        break;
    case TOOL_SAVE:
        set_tool_cursor(editor, BUTTON_PITCH, 0, EDITOR_CURSOR_MEDIUM);
        break;
    case TOOL_RESET:
        set_tool_cursor(editor, BUTTON_PITCH, RESET_Y, EDITOR_CURSOR_MEDIUM);
        break;
    default:
        if (cursor >= TOOL_FIRST_PRESET && editor->cursor < TOOL_LENS_END) {
            editor->lens = cursor - TOOL_FIRST_PRESET;
        }
        editor->cursor_width = EDITOR_CURSOR_HIDDEN;
        break;
    }

    if (buttons[0].pressed & PAD_A) {
        switch (editor->cursor) {
        case TOOL_MOVE:
            editor_open_position(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case TOOL_SCALE:
            editor_open_scale(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case TOOL_ROTATE:
            editor_open_rotation(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case TOOL_TEXTURE:
            editor_open_texture(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case TOOL_BRUSH:
            switch_to_brush(editor);
            return;
        case TOOL_BACK:
            back_to_blend(editor);
            return;
        case TOOL_SAVE:
            finish_letter_edit(editor);
            return;
        case TOOL_RESET:
            editor->selected = EDITOR_NO_SELECTION;
            editor->lens = 0;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        default:
            editor_open_tools(editor);
            editor->cursor = TOOL_LENS;
            return;
        }
    } else if (buttons[0].pressed & PAD_B) {
        cursor = editor->cursor;
        if (cursor == TOOL_BACK) {
            back_to_blend(editor);
            return;
        } else if (cursor >= TOOL_WORD) {
            editor_open_tools(editor);
            editor->cursor = TOOL_LENS;
            return;
        } else {
            editor->cursor = TOOL_BACK;
        }
    }

    if (buttons[0].pressed & PAD_Y) {
        editor->restore_requested = 1;
    }
}

void editor_texture_controls(Editor3D *editor)
{
    int cursor;

    if ((buttons[0].pressed & PAD_LEFT) || editor_direction_repeats(PAD_LEFT)) {
        cursor = editor->cursor;
        if (cursor > TOOL_MOVE && cursor <= TOOL_SAVE) {
            editor->cursor = cursor - 1;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (cursor >= TOOL_FIRST_PRESET &&
                   editor->cursor < TOOL_FIRST_PRESET + EDITOR_TEXTURE_COUNT) {
            editor->cursor =
                (cursor - TOOL_FIRST_PRESET + EDITOR_TEXTURE_COUNT - 1) %
                    EDITOR_TEXTURE_COUNT +
                TOOL_FIRST_PRESET;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if ((buttons[0].pressed & PAD_RIGHT) ||
               editor_direction_repeats(PAD_RIGHT)) {
        if (editor->cursor < TOOL_SAVE) {
            editor->cursor++;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (editor->cursor >= TOOL_FIRST_PRESET &&
                   editor->cursor < TOOL_FIRST_PRESET + EDITOR_TEXTURE_COUNT) {
            editor->cursor = (editor->cursor - TOOL_FIRST_PRESET + 1) %
                                 EDITOR_TEXTURE_COUNT +
                             TOOL_FIRST_PRESET;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    }

    cursor = editor->cursor;
    switch (cursor) {
    case TOOL_MOVE:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_SCALE:
        set_tool_cursor(editor, TOOL_SCALE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_ROTATE:
        set_tool_cursor(editor, TOOL_ROTATE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_LENS:
        set_tool_cursor(editor, TOOL_LENS_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_TEXTURE:
        set_tool_cursor(editor, TOOL_TEXTURE_X, 0, EDITOR_CURSOR_SMALL);
        break;
    case TOOL_BRUSH:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_WIDE);
        break;
    case TOOL_BACK:
        set_tool_cursor(editor, 0, 0, EDITOR_CURSOR_MEDIUM);
        break;
    case TOOL_SAVE:
        set_tool_cursor(editor, BUTTON_PITCH, 0, EDITOR_CURSOR_MEDIUM);
        break;
    default:
        if (cursor >= TOOL_FIRST_PRESET &&
            editor->cursor < TOOL_FIRST_PRESET + EDITOR_TEXTURE_COUNT) {
            editor->texture_index = cursor - TOOL_FIRST_PRESET;
        }
        editor->cursor_width = EDITOR_CURSOR_HIDDEN;
        break;
    }

    if (buttons[0].pressed & PAD_A) {
        switch (editor->cursor) {
        case TOOL_MOVE:
            editor_open_position(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case TOOL_SCALE:
            editor_open_scale(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case TOOL_ROTATE:
            editor_open_rotation(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case TOOL_LENS:
            editor_open_lens(editor);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        case TOOL_BRUSH:
            switch_to_brush(editor);
            break;
        case TOOL_BACK:
            back_to_blend(editor);
            break;
        case TOOL_SAVE:
            finish_letter_edit(editor);
            break;
        default:
            editor_open_tools(editor);
            editor->cursor = TOOL_TEXTURE;
            break;
        }
    } else if (buttons[0].pressed & PAD_B) {
        cursor = editor->cursor;
        if (cursor == TOOL_BACK) {
            back_to_blend(editor);
        } else if (cursor >= TOOL_FIRST_PRESET) {
            editor_open_tools(editor);
            editor->cursor = TOOL_TEXTURE;
        } else {
            editor->cursor = TOOL_BACK;
        }
    }
}
