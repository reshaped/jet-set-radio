/* common subexpression elimination is off for editor_brush_controls, the
 * file's one function */
#pragma opt_common_subs off
#include "editor/editor2d.h"
#include "editor/editor_menu.h"
#include "input/input.h"
#include "draw/texture_buffer.h"

#define MOVE_SOUND() PLAY_MENU_SOUND(MENU_SOUND_CURSOR)
#define SELECT_SOUND() PLAY_MENU_SOUND(MENU_SOUND_CONFIRM)
#define SET_CURSOR(sprite, x, y)                                               \
    do {                                                                       \
        editor->cursor_sprite = (sprite);                                      \
        editor->cursor_x = (x);                                                \
        editor->cursor_y = (y);                                                \
    } while (0)

void editor_brush_controls(Editor2D *editor)
{
    int cursor;

    if ((buttons[0].pressed & PAD_LEFT) || editor_direction_repeats(PAD_LEFT)) {
        cursor = editor->cursor;
        if (cursor > BRUSH_TOOL_PAINT && cursor <= BRUSH_TOOL_SAVE) {
            if (editor->mode == BRUSH_TOOLS) {
                editor->cursor = cursor - 1;
                MOVE_SOUND();
            }
        } else if (cursor >= BRUSH_COLOR_FIRST && editor->cursor < FIRST_GRAY) {
            int color = cursor - BRUSH_COLOR_FIRST;
            if (color % COLOR_COLUMNS) {
                editor->cursor--;
                MOVE_SOUND();
            } else {
                editor->cursor = FIRST_GRAY + color / COLOR_COLUMNS;
                MOVE_SOUND();
            }
        } else if (cursor >= FIRST_GRAY && editor->cursor < FIRST_ZOOM) {
            editor->cursor = (cursor + (-FIRST_GRAY)) * COLOR_COLUMNS +
                             (BRUSH_COLOR_FIRST + COLOR_COLUMNS - 1);
            MOVE_SOUND();
        } else if (cursor > FIRST_ZOOM && editor->cursor < CLEAR_YES) {
            editor->cursor--;
            editor->zoom = editor->cursor + (-FIRST_ZOOM);
            MOVE_SOUND();
        } else if (cursor == CLEAR_NO) {
            editor->cursor = CLEAR_YES;
            MOVE_SOUND();
        }
    } else if ((buttons[0].pressed & PAD_RIGHT) ||
               editor_direction_repeats(PAD_RIGHT)) {
        cursor = editor->cursor;
        if (cursor >= BRUSH_TOOL_PAINT && cursor < BRUSH_TOOL_SAVE) {
            if (editor->mode == BRUSH_TOOLS) {
                editor->cursor = cursor + 1;
                MOVE_SOUND();
            }
        } else if (cursor >= BRUSH_COLOR_FIRST && editor->cursor < FIRST_GRAY) {
            int color = cursor - BRUSH_COLOR_FIRST;
            if (color % COLOR_COLUMNS < COLOR_COLUMNS - 1) {
                editor->cursor++;
                MOVE_SOUND();
            } else {
                editor->cursor = FIRST_GRAY + color / COLOR_COLUMNS;
                MOVE_SOUND();
            }
        } else if (cursor >= FIRST_GRAY && editor->cursor < FIRST_ZOOM) {
            editor->cursor =
                (cursor + (-FIRST_GRAY)) * COLOR_COLUMNS + BRUSH_COLOR_FIRST;
            MOVE_SOUND();
        } else if (cursor >= FIRST_ZOOM && editor->cursor < CLEAR_YES - 1) {
            editor->cursor++;
            editor->zoom = editor->cursor + (-FIRST_ZOOM);
            MOVE_SOUND();
        } else if (cursor == CLEAR_YES) {
            editor->cursor = CLEAR_NO;
            MOVE_SOUND();
        }
    }

    if ((buttons[0].pressed & PAD_UP) || editor_direction_repeats(PAD_UP)) {
        cursor = editor->cursor;
        if (cursor >= BRUSH_COLOR_FIRST && cursor < FIRST_GRAY) {
            if ((cursor - BRUSH_COLOR_FIRST) / COLOR_COLUMNS) {
                editor->cursor -= COLOR_COLUMNS;
                MOVE_SOUND();
            } else {
                editor->cursor += BOTTOM_ROW * COLOR_COLUMNS;
                MOVE_SOUND();
            }
        } else if (cursor >= FIRST_GRAY && editor->cursor < FIRST_ZOOM) {
            if (cursor > FIRST_GRAY) {
                editor->cursor--;
                MOVE_SOUND();
            } else {
                editor->cursor = FIRST_ZOOM - 1;
                MOVE_SOUND();
            }
        }
    } else if ((buttons[0].pressed & PAD_DOWN) ||
               editor_direction_repeats(PAD_DOWN)) {
        cursor = editor->cursor;
        if (cursor >= BRUSH_COLOR_FIRST && cursor < FIRST_GRAY) {
            if ((cursor - BRUSH_COLOR_FIRST) / COLOR_COLUMNS < BOTTOM_ROW) {
                editor->cursor += COLOR_COLUMNS;
                MOVE_SOUND();
            } else {
                editor->cursor -= BOTTOM_ROW * COLOR_COLUMNS;
                MOVE_SOUND();
            }
        } else if (cursor >= FIRST_GRAY && editor->cursor < FIRST_ZOOM) {
            if (editor->cursor < FIRST_ZOOM - 1) {
                editor->cursor++;
                MOVE_SOUND();
            } else {
                editor->cursor = FIRST_GRAY;
                MOVE_SOUND();
            }
        }
    }

    if (buttons[0].pressed & PAD_X) {
        if (editor->mode == BRUSH_PAINT) {
            editor_commit_work_layer(editor);
        }
        if (editor->mode != BRUSH_ERASE) {
            editor->mode = BRUSH_ERASE;
            editor->cursor = BRUSH_TOOL_ERASE;
            editor_convert_work_layer(editor);
            return;
        }
    }

    if (buttons[0].pressed & PAD_A) {
        cursor = editor->cursor;
        switch (cursor) {
        case BRUSH_TOOL_PAINT:
            editor->mode = BRUSH_PAINT;
            editor->cursor = editor->palette_cursor;
            SELECT_SOUND();
            return;
        case BRUSH_TOOL_ZOOM:
            editor->mode = BRUSH_ZOOM;
            editor->cursor = editor->zoom + FIRST_ZOOM;
            SELECT_SOUND();
            return;
        case BRUSH_TOOL_LAYER:
            if (!editor->layer) {
                editor->layer = 1;
            } else {
                editor->layer = 0;
            }
            editor_commit_work_layer(editor);
            SELECT_SOUND();
            return;
        case BRUSH_TOOL_LETTERS:
            editor->zoom = 0;
            editor_set_menu_mode(EDITOR_MENU_LETTERS);
            SELECT_SOUND();
            return;
        case BRUSH_TOOL_SAVE:
            editor->zoom = 0;
            editor_set_menu_mode(EDITOR_MENU_SAVE_BRUSH);
            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE,
                        GARAGE_SOUND_SAVE, -1);
            return;
        case BRUSH_TOOL_ERASE:
            if (editor->mode == BRUSH_ERASE) {
                editor->mode = BRUSH_TOOLS;
                editor_convert_work_layer(editor);
            } else {
                editor->mode = BRUSH_ERASE;
                editor_convert_work_layer(editor);
                SELECT_SOUND();
            }
            return;
        case BRUSH_TOOL_CLEAR:
            editor->mode = BRUSH_CLEAR;
            editor->cursor = CLEAR_NO;
            SELECT_SOUND();
            return;
        case CLEAR_YES:
            clear_texture_buffer(editor->canvas, editor->layer);
            clear_texture_buffer(editor->canvas, CANVAS_WORK);
            editor->mode = BRUSH_TOOLS;
            editor->cursor = BRUSH_TOOL_CLEAR;
            return;
        case CLEAR_NO:
            editor->mode = BRUSH_TOOLS;
            editor->cursor = BRUSH_TOOL_CLEAR;
            return;
        default:
            if (cursor >= BRUSH_COLOR_FIRST && editor->cursor < FIRST_ZOOM) {
                editor_commit_work_layer(editor);
                editor->mode = BRUSH_TOOLS;
                editor->cursor = BRUSH_TOOL_PAINT;
            } else if (cursor >= FIRST_ZOOM && editor->cursor < CLEAR_YES) {
                editor->mode = BRUSH_TOOLS;
                editor->cursor = BRUSH_TOOL_ZOOM;
            }
            break;
        }
    } else if (buttons[0].pressed & PAD_B) {
        switch (editor->mode) {
        case BRUSH_PAINT:
            editor_commit_work_layer(editor);
            editor->mode = BRUSH_TOOLS;
            editor->cursor = BRUSH_TOOL_PAINT;
            return;
        case BRUSH_ERASE:
            editor->mode = BRUSH_TOOLS;
            editor_convert_work_layer(editor);
            return;
        case BRUSH_CLEAR:
            editor->mode = BRUSH_TOOLS;
            editor->cursor = BRUSH_TOOL_CLEAR;
            return;
        case BRUSH_ZOOM:
            editor->mode = BRUSH_TOOLS;
            editor->cursor = BRUSH_TOOL_ZOOM;
            return;
        }
    }

    cursor = editor->cursor;
    switch (cursor) {
    case BRUSH_TOOL_PAINT:
        SET_CURSOR(BRUSH_CURSOR_MEDIUM, PAINT_TOOL_X, 0.0F);
        break;
    case BRUSH_TOOL_ERASE:
        SET_CURSOR(BRUSH_CURSOR_MEDIUM, ERASE_TOOL_X, 0.0F);
        break;
    case BRUSH_TOOL_CLEAR:
        SET_CURSOR(BRUSH_CURSOR_MEDIUM, CLEAR_TOOL_X, 0.0F);
        break;
    case BRUSH_TOOL_ZOOM:
        SET_CURSOR(BRUSH_CURSOR_MEDIUM, ZOOM_TOOL_X, 0.0F);
        break;
    case BRUSH_TOOL_LAYER:
        SET_CURSOR(BRUSH_CURSOR_HIDDEN, 0.0F, 0.0F);
        break;
    case BRUSH_TOOL_LETTERS:
        SET_CURSOR(BRUSH_CURSOR_WIDE, 0.0F, 0.0F);
        break;
    case BRUSH_TOOL_SAVE:
        SET_CURSOR(BRUSH_CURSOR_MEDIUM, SAVE_TOOL_X, 0.0F);
        break;
    case CLEAR_YES:
        SET_CURSOR(BRUSH_CURSOR_MEDIUM, CLEAR_YES_X, CLEAR_CHOICE_Y);
        break;
    case CLEAR_NO:
        SET_CURSOR(BRUSH_CURSOR_MEDIUM, CLEAR_NO_X, CLEAR_CHOICE_Y);
        break;
    default:
        /* a swatch or gray becomes the brush's color as soon as the cursor
         * rests on it. palette_cursor keeps it for the paint tool to return
         * to */
        if (cursor >= BRUSH_COLOR_FIRST && editor->cursor < FIRST_GRAY) {
            int color = cursor - BRUSH_COLOR_FIRST;
            editor->palette_cursor = cursor;
            SET_CURSOR(BRUSH_CURSOR_SWATCH,
                       (color % COLOR_COLUMNS) * SWATCH_PITCH + SWATCH_X,
                       (color / COLOR_COLUMNS) * SWATCH_PITCH + SWATCH_Y);
            editor->color = editor_brush_color(color);
        }
        if (editor->cursor >= FIRST_GRAY && editor->cursor < FIRST_ZOOM) {
            int gray = editor->cursor + (-FIRST_GRAY);
            editor->palette_cursor = editor->cursor;
            SET_CURSOR(BRUSH_CURSOR_SWATCH, GRAY_X,
                       gray * SWATCH_PITCH + SWATCH_Y);
            /* (gray << 5) - gray is gray * GRAY_STEP */
            editor->color =
                editor_brush_color(LIGHTEST_COLOR - ((gray << 5) - gray));
        }
        if (editor->cursor >= FIRST_ZOOM && editor->cursor < CLEAR_YES) {
            unsigned zoom = editor->cursor + (-FIRST_ZOOM);
            SET_CURSOR(BRUSH_CURSOR_PREVIEW, zoom * ZOOM_PITCH + ZOOM_X,
                       ZOOM_Y);
        }
        break;
    }
}
