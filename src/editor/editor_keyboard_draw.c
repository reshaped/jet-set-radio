#include "editor/editor_draw_ui.h"

/* the key cursor's place on KEY_BLEND, column 13 of row 4, in pixels */
#define BLEND_KEY_X 507
#define BLEND_KEY_Y 404

/* common subexpression elimination is off for editor_draw_keyboard, the
 * file's one function */
#pragma opt_common_subs off
void editor_draw_keyboard(Editor3D *editor)
{
    RenderScreen full = editor_keyboard_screen;
    EditorScreens views = editor_keyboard_views;
    SpritePoint clip[2], cursor[2];
    const char *title;

    CLIP_EDITOR_VIEW(clip, views, editor->size);
    cursor[0].x = 1;
    cursor[0].y = clip[0].y;
    cursor[1].x = 18;
    cursor[1].y = clip[1].y;
    njSetScreen(editor_view_at(&views, editor->size));
    njUserClipping(CLIP_INSIDE, clip);
    editor_draw_letters(editor, 0);
    njUserClipping(CLIP_DISABLE, clip);
    if (!editor->model_task) {
        njUserClipping(CLIP_INSIDE, cursor);
        editor_draw_cursor(editor);
        njUserClipping(CLIP_DISABLE, cursor);
    }
    njSetScreen(&full);

    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767);
    DRAW_EDITOR_SPRITES(editor_keyboard_frame, 0, 0, -32766);
    if (!editor->alphabet) {
        DRAW_EDITOR_SPRITES(editor_kana_grid, 0, 0, -32765);
        DRAW_EDITOR_SPRITES(editor_kana_labels, 0, 0, -32763);
    } else {
        DRAW_EDITOR_SPRITES(editor_latin_grid, 0, 0, -32765);
        DRAW_EDITOR_SPRITES(editor_latin_labels, 0, 0, -32763);
    }
    switch (editor->cursor_width) {
    case EDITOR_CURSOR_SMALL: {
        SpriteList **key = &editor_key_cursor_small;
        position_sprites(*key, editor->cursor_x, editor->cursor_y, -32764.0F);
        draw_sprites(&markedit_00_set_000, editor_key_cursor_small);
    } break;
    case EDITOR_CURSOR_MEDIUM:
        color_sprites(editor_key_cursor_medium, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_key_cursor_medium, editor->cursor_x,
                            editor->cursor_y, -32764);
        break;
    case EDITOR_CURSOR_WIDE:
        color_sprites(editor_key_cursor_wide, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_key_cursor_wide, editor->cursor_x,
                            editor->cursor_y, -32764);
        break;
    }
    /* a tag without letters grays KEY_BLEND while the cursor is elsewhere */
    if (!editor->count && editor->cursor != KEY_BLEND) {
        color_sprites(editor_key_cursor_medium, DISABLED_COLOR);
        DRAW_EDITOR_SPRITES(editor_key_cursor_medium, BLEND_KEY_X, BLEND_KEY_Y,
                            -32763.5F);
    }
    DRAW_EDITOR_SPRITES(editor_keyboard_overlay, 0, 0, -3);
    set_text_font(0);
    switch (editor->cursor) {
    case KEY_BACK:
        title = EDITOR_LABEL(LABEL_KEYBOARD_BACK);
        break;
    case KEY_BRUSH:
        title = EDITOR_LABEL(LABEL_BRUSH);
        break;
    case KEY_BLEND:
        title = EDITOR_LABEL(LABEL_KEYBOARD_BLEND);
        break;
    default:
        title = EDITOR_LABEL(LABEL_KEYBOARD);
        break;
    }
    draw_plain_text(TITLE_X - plain_full_width(title) / 2, TITLE_Y, -2, title);
    set_text_font(1);
    draw_scaled_color_text(
        320 - full_text_width(EDITOR_LABEL(LABEL_KEYBOARD_HINT), 0.75F) / 2,
        232, -2, EDITOR_LABEL(LABEL_KEYBOARD_HINT), 0xff000000, 0.75F);
}
