/* common subexpression elimination is off for editor_draw_brush_panel, the
 * file's one function */
#pragma opt_common_subs off
#include "draw/rectangle.h"
#include "editor/editor2d.h"
#include "game.h"
#include "editor/editor_draw_ui.h"

#if defined(JGR_EU) || defined(JGR_JP)
#define LEFT_HINT_X 50
#define RIGHT_HINT_SCALE 0.7F
#else
#define LEFT_HINT_X 60
#define RIGHT_HINT_SCALE 0.75F
#endif

/* the paint hints under the canvas. LABEL_PAINT_LEFT, width pixels wide,
 * is centered on x1, and LABEL_PAINT_RIGHT starts at x2 */
#define DRAW_PAINT_HINTS(width, x1, x2)                                        \
    do {                                                                       \
        int offset = (width) / 2;                                              \
        int text_y = HINT_Y;                                                   \
        draw_scaled_color_text((x1) - offset, text_y, -2.0F,                   \
                               EDITOR_LABEL(LABEL_PAINT_LEFT), 0xff000000,     \
                               0.75F);                                         \
        draw_scaled_color_text((x2), HINT_Y, -2.0F,                            \
                               EDITOR_LABEL(LABEL_PAINT_RIGHT), 0xff000000,    \
                               RIGHT_HINT_SCALE);                              \
    } while (0)

void editor_draw_brush_panel(Editor2D *editor)
{
    unsigned i, gray, j;
    RenderScreen screen = editor_brush_overlay_screen;
    const char *title = 0;
    const char *left = 0;
    const char *right = 0;
    float x, y;

    njSetScreen(&screen);
    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767.0F);
    DRAW_EDITOR_SPRITES(editor_brush_frame, 0, 0, -32766.0F);
    DRAW_EDITOR_SPRITES(editor_brush_toolbar, 0, 0, -32763.0F);
    switch (editor->cursor) {
    case BRUSH_TOOL_PAINT:
        if (!editor->layer) {
            title = EDITOR_LABEL(LABEL_PAINT_LAYER_0);
        } else {
            title = EDITOR_LABEL(LABEL_PAINT_LAYER_1);
        }
        break;
    case BRUSH_TOOL_ERASE:
        title = EDITOR_LABEL(LABEL_ERASE);
        break;
    case BRUSH_TOOL_CLEAR:
        if (!editor->layer) {
            title = EDITOR_LABEL(LABEL_CLEAR_LAYER_0);
        } else {
            title = EDITOR_LABEL(LABEL_CLEAR_LAYER_1);
        }
        break;
    case BRUSH_TOOL_ZOOM:
        title = EDITOR_LABEL(LABEL_ZOOM);
        break;
    case BRUSH_TOOL_LAYER:
        if (!editor->layer) {
            title = EDITOR_LABEL(LABEL_SWITCH_FROM_0);
        } else {
            title = EDITOR_LABEL(LABEL_SWITCH_FROM_1);
        }
        break;
    case BRUSH_TOOL_LETTERS:
        title = EDITOR_LABEL(LABEL_LETTERS);
        break;
    case BRUSH_TOOL_SAVE:
        title = EDITOR_LABEL(LABEL_SAVE);
        break;
    }

    switch (editor->mode) {
    case BRUSH_ERASE:
        if (!editor->layer) {
            title = EDITOR_LABEL(LABEL_ERASE_LAYER_0);
        } else {
            title = EDITOR_LABEL(LABEL_ERASE_LAYER_1);
        }
        left = EDITOR_LABEL(LABEL_BRUSH_HINT);
        right = EDITOR_LABEL(LABEL_ERASE_HINT);
        break;
    case BRUSH_PAINT:
        if (!editor->layer) {
            title = EDITOR_LABEL(LABEL_PAINT_LAYER_0);
        } else {
            title = EDITOR_LABEL(LABEL_PAINT_LAYER_1);
        }
        left = EDITOR_LABEL(LABEL_BRUSH_HINT);
        right = EDITOR_LABEL(LABEL_PAINT_HINT);
        break;
    case BRUSH_CLEAR:
        if (!editor->layer) {
            title = EDITOR_LABEL(LABEL_CLEAR_LAYER_0);
        } else {
            title = EDITOR_LABEL(LABEL_CLEAR_LAYER_1);
        }
        break;
    case BRUSH_ZOOM:
        title = EDITOR_LABEL(LABEL_ZOOM);
        break;
    }
    set_text_font(0);
    if (title) {
        draw_plain_text(TITLE_X - plain_full_width(title) / 2, TITLE_Y, -2.0F,
                        title);
    }

    if (!editor->zoom) {
        DRAW_EDITOR_SPRITES(editor_brush_hints_bar, 0, 0, -3.0F);
        set_text_font(1);
        if (left) {
            draw_scaled_color_text(LEFT_HINT_X, TOP_HINT_Y, -2.0F, left,
                                   0xfff0f0f0, 0.75F);
        }
        if (right) {
            draw_scaled_color_text(320, TOP_HINT_Y, -2.0F, right, 0xfff0f0f0,
                                   RIGHT_HINT_SCALE);
        }
        if (editor->mode == BRUSH_ERASE) {
            int offset =
                full_text_width(EDITOR_LABEL(LABEL_ERASE_HELP), 0.75F) / 2;
            draw_scaled_color_text(320 - offset, HINT_Y, -2.0F,
                                   EDITOR_LABEL(LABEL_ERASE_HELP), 0xff000000,
                                   0.75F);
        } else {
#if defined(JGR_EU) || defined(JGR_JP)
            int width = full_text_width(EDITOR_LABEL(LABEL_PAINT_LEFT), 0.75F);
            if (language == LANGUAGE_GERMAN) {
                DRAW_PAINT_HINTS(width, 184, 321);
            } else if (language == LANGUAGE_FRENCH) {
                /* a float x1 makes x1 - offset a float subtraction, which
                 * the other calls make in int */
                DRAW_PAINT_HINTS(width, 199.0F, 376);
            } else {
                DRAW_PAINT_HINTS(width, 184, 336);
            }
#else
            DRAW_PAINT_HINTS(
                full_text_width(EDITOR_LABEL(LABEL_PAINT_LEFT), 0.75F), 184,
                336);
#endif
        }
    }

    if (!editor->layer) {
        if (editor->cursor == BRUSH_TOOL_LAYER) {
            DRAW_EDITOR_SPRITES(editor_layer0_hover_icon, 0, 0, -32762.0F);
        } else if (editor->mode) {
            DRAW_EDITOR_SPRITES(editor_layer0_active_icon, 0, 0, -32762.0F);
        } else {
            DRAW_EDITOR_SPRITES(editor_layer0_idle_icon, 0, 0, -32762.0F);
        }
    } else {
        if (editor->cursor == BRUSH_TOOL_LAYER) {
            DRAW_EDITOR_SPRITES(editor_layer1_hover_icon, 0, 0, -32762.0F);
        } else if (editor->mode) {
            DRAW_EDITOR_SPRITES(editor_layer1_active_icon, 0, 0, -32762.0F);
        } else {
            DRAW_EDITOR_SPRITES(editor_layer1_idle_icon, 0, 0, -32762.0F);
        }
    }

    switch (editor->cursor_sprite) {
    case BRUSH_CURSOR_HIDDEN:
        break;
    case BRUSH_CURSOR_MEDIUM:
        color_sprites(editor_button_cursor_medium, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, editor->cursor_x,
                            editor->cursor_y, -32764.0F);
        break;
    case BRUSH_CURSOR_WIDE:
        color_sprites(editor_button_cursor_wide, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_wide, editor->cursor_x,
                            editor->cursor_y, -32764.0F);
        break;
    case BRUSH_CURSOR_SWATCH:
        editor_draw_flash(editor, editor->cursor_x, editor->cursor_y,
                          editor->cursor_x + SWATCH_SIZE,
                          editor->cursor_y + SWATCH_SIZE);
        break;
    case BRUSH_CURSOR_PREVIEW:
        draw_rectangle(editor->cursor_x, editor->cursor_y,
                       editor->cursor_x + ZOOM_WIDTH,
                       editor->cursor_y + ZOOM_HEIGHT, -32764.0F,
                       SELECTED_COLOR, NJD_FILL);
        draw_rectangle(editor->cursor_x, editor->cursor_y,
                       editor->cursor_x + ZOOM_WIDTH,
                       editor->cursor_y + ZOOM_HEIGHT, -2.0F, FRAME_BLUE, 0);
        break;
    }

    if (editor->mode == BRUSH_PAINT) {
        for (i = 0; i < COLOR_COUNT; ++i) {
            x = (i % COLOR_COLUMNS) * SWATCH_PITCH + SWATCH_X;
            y = (i / COLOR_COLUMNS) * SWATCH_PITCH + SWATCH_Y;
            draw_rectangle(x, y, x + SWATCH_SIZE, y + SWATCH_SIZE, -3.0F,
                           editor_brush_color(i), NJD_FILL);
        }
        j = 0;
        gray = 0;
        do {
            x = GRAY_X;
            y = j * SWATCH_PITCH + SWATCH_Y;
            draw_rectangle(x, y, x + SWATCH_SIZE, y + SWATCH_SIZE, -3.0F,
                           editor_brush_color(COLOR_COUNT - 1 - gray),
                           NJD_FILL);
            ++j;
            gray += GRAY_STEP;
        } while (j < COLOR_LEVELS);
        /* the brush's color, in a dark blue frame a pixel wide */
        draw_rectangle(432.0F, 389.0F, 470.0F, 427.0F, -3.0F, FRAME_BLUE,
                       NJD_FILL);
        draw_rectangle(433.0F, 390.0F, 469.0F, 426.0F, -2.0F, editor->color,
                       NJD_FILL);
        color_sprites(editor_button_cursor_medium, 0xffffffff);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, PAINT_TOOL_X, 0,
                            -32764.0F);
    } else if (editor->mode == BRUSH_CLEAR) {
        DRAW_EDITOR_SPRITES(editor_clear_confirm_labels, 0, 0, -2.0F);
        color_sprites(editor_button_cursor_medium, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, editor->cursor_x,
                            editor->cursor_y, -3.0F);
#if !defined(JGR_EU) && !defined(JGR_JP)
        DRAW_EDITOR_SPRITES(editor_clear_confirm_panel, 0, 0, -4.0F);
#endif
        color_sprites(editor_button_cursor_medium, 0xffffffff);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, CLEAR_TOOL_X, 0,
                            -32764.0F);
    } else if (editor->mode == BRUSH_ZOOM) {
        SpriteList **sprite = &editor_zoom_cursor;
        position_sprites(*sprite, (unsigned)editor->zoom * ZOOM_PITCH, 0,
                         -3.0F);
        draw_sprites(&markedit_00_set_000, editor_zoom_cursor);
        color_sprites(editor_button_cursor_medium, 0xffffffff);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, ZOOM_TOOL_X, 0,
                            -32764.0F);
        DRAW_EDITOR_SPRITES(editor_zoom_panel, 0, 0, -32762.0F);
    }
    if (!editor->mode) {
        DRAW_EDITOR_SPRITES(editor_brush_idle_panel, 0, 0, -32765.0F);
    } else {
        DRAW_EDITOR_SPRITES(editor_brush_active_panel, 0, 0, -32765.0F);
    }
}
