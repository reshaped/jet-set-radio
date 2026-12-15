#include "editor/editor_draw_ui.h"
#include "textures/interface.h"
#include "editor/editor_message.h"
#include "draw/sprites.h"
#include "text/text.h"

/* the first row's y and the rows' pitch, in pixels */
#define ROW_Y 162
#define ROW_PITCH 26
/* the button row's sprite offset on y */
#define BUTTON_ROW_Y (-94)
/* the button cursor's offsets on the left, right and OK buttons */
#define LEFT_BUTTON_X (-237)
#define RIGHT_BUTTON_X (-130)
#define OK_BUTTON_X (-183)
#define BUTTON_Y (-30)

/* common subexpression elimination and loop unrolling are off for
 * editor_draw_message, the file's one function */
#pragma opt_common_subs off
#pragma opt_unroll_loops off
void editor_draw_message(EditorMessage lines, int choice)
{
    unsigned i;

    DRAW_EDITOR_SPRITES(editor_message_box, 0, 0, -1);
    set_text_font(0);
    for (i = 0; i < MESSAGE_ROWS; i++) {
        const char *line = lines[i];
        if (line) {
            draw_text(320 - plain_full_width(line) / 2, ROW_Y + i * ROW_PITCH,
                      -0.6F, lines[i], 0xfff0f0f0);
        }
    }
    if (choice == MESSAGE_OK) {
        float x, y;

        x = OK_BUTTON_X;
        y = BUTTON_Y;
        color_sprites(editor_button_cursor_medium, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, x, y, -0.8F);
        DRAW_EDITOR_SPRITES(editor_ok_button_label, 0, BUTTON_ROW_Y, -0.7F);
    } else if (choice) {
        float x, y;

        DRAW_EDITOR_SPRITES(editor_choice_buttons_bg, 0, BUTTON_ROW_Y, -0.9F);
        switch (choice) {
        case MESSAGE_LEFT:
            x = LEFT_BUTTON_X;
            y = BUTTON_Y;
            break;
        case MESSAGE_RIGHT:
            x = RIGHT_BUTTON_X;
            y = BUTTON_Y;
            break;
            /* the port returns on any other choice, which would leave x and y
             * unset */
#ifdef NONMATCHING
        default:
            return;
#endif
        }
        color_sprites(editor_button_cursor_medium, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, x, y, -0.8F);
        DRAW_EDITOR_SPRITES(editor_choice_buttons_labels, 0, BUTTON_ROW_Y,
                            -0.7F);
    }
}
