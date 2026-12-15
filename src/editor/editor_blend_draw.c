#include "draw/rectangle.h"
#include "editor/editor_views.h"
#include "editor/editor_draw_ui.h"
#include "editor/editor_glyph.h"

/* copy propagation and common subexpression elimination are off for
 * editor_draw_blend, the file's one function */
#pragma opt_propagation off
#pragma opt_common_subs off
void editor_draw_blend(Editor3D *editor)
{
    RenderScreen full = editor_blend_screen;
    RenderScreen letter = editor_blend_letter;
    EditorScreens views = editor_blend_views;
    SpritePoint clip[2];
    const char *title = 0;
    unsigned i;
    RenderScreen *thumb = editor_view_at(&views, editor->size);
    float x = thumb->cx;
    float half_width = thumb->w * 0.5F;
    float y = thumb->cy;
    float left = x - half_width;
    float top = y - thumb->h * 0.5F;
    float right = x + half_width;
    float bottom = y + thumb->h * 0.5F;
    int marker_flags = editor->cursor >= BLEND_ALL;

    /* the thumbnail's clip corners, computed and discarded. unlike
     * editor_draw_confirm's thumbnail, this one draws unclipped */
    njRoundOff(left / 32.0F);
    njRoundOff(top / 32.0F);
    njRoundOff(right / 32.0F);
    njRoundOff(bottom / 32.0F);
    njSetScreen(editor_view_at(&views, editor->size));
    editor_draw_scaled_letters(editor, marker_flags, 0.75F);

    clip[0].x = njRoundOff((letter.cx - letter.w * 0.5F) / 32.0F);
    clip[0].y = njRoundOff((letter.cy - letter.h * 0.5F) / 32.0F);
    clip[1].x = njRoundOff((letter.cx + letter.w * 0.5F) / 32.0F) + -1.0F;
    clip[1].y = njRoundOff((letter.cy + letter.h * 0.5F) / 32.0F) + -1.0F;
    njSetScreen(&letter);
    njUserClipping(CLIP_INSIDE, clip);
    editor_draw_selected(editor);
    njUserClipping(CLIP_DISABLE, clip);
    njSetScreen(&full);

    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767);
    position_sprites(editor_tools_frame, 0, 0, -32766);
    DRAW_EDITOR_SPRITES(editor_blend_panel, 0, 0, -32765);
    draw_sprites(&markedit_00_set_000, editor_tools_frame);
    DRAW_EDITOR_SPRITES(editor_blend_labels, 0, 0, -32763);
    DRAW_EDITOR_SPRITES(editor_footer_bar, 0, 0, -3);

    switch (editor->cursor_width) {
    case EDITOR_CURSOR_MEDIUM:
        color_sprites(editor_button_cursor_medium, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, editor->cursor_x,
                            editor->cursor_y, -32764);
        break;
    case EDITOR_CURSOR_WIDE:
        color_sprites(editor_button_cursor_wide, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_wide, editor->cursor_x,
                            editor->cursor_y, -32764);
        break;
    }
    switch (editor->cursor) {
    case BLEND_ADJUST:
        title = EDITOR_LABEL(LABEL_BLEND);
        set_text_font(1);
        draw_scaled_color_text(
            320 - full_text_width(EDITOR_LABEL(LABEL_BLEND_HINT), 0.75F) / 2,
            HINT_Y, -2, EDITOR_LABEL(LABEL_BLEND_HINT), 0xff000000, 0.75F);
        break;
    case BLEND_BRUSH:
        title = EDITOR_LABEL(LABEL_BRUSH);
        break;
    case BLEND_BACK:
        title = EDITOR_LABEL(LABEL_BLEND_BACK);
        break;
    case BLEND_TOOLS:
        title = EDITOR_LABEL(LABEL_BLEND_TOOLS);
        break;
    default:
        if (editor->cursor >= BLEND_ALL) {
            title = EDITOR_LABEL(LABEL_BLEND);
        }
        break;
    }
    if (title) {
        set_text_font(0);
        draw_plain_text(TITLE_X - plain_full_width(title) / 2, TITLE_Y, -2,
                        title);
    }
    if (editor->cursor >= BLEND_ALL) {
        if (editor->cursor == BLEND_ALL) {
            color_sprites(editor_select_all_highlight, SELECTED_COLOR);
            DRAW_EDITOR_SPRITES(editor_select_all_highlight, 0, 0, -32764);
        } else {
            color_sprites(editor_select_all_highlight, UNSELECTED_COLOR);
            DRAW_EDITOR_SPRITES(editor_select_all_highlight, 0, 0, -32764);
        }
        DRAW_EDITOR_SPRITES(editor_blend_letter_bar, 0, 0, -32765);
        color_sprites(editor_button_cursor_wide, -1);
        DRAW_EDITOR_SPRITES(editor_button_cursor_wide, BLEND_ADJUST_X, 0,
                            -32764);
        set_text_font(1);
        if (editor->cursor != BLEND_RESET) {
            draw_scaled_color_text(96, TOP_HINT_Y, -2,
                                   EDITOR_LABEL(LABEL_BLEND_SELECTION),
                                   0xfff0f0f0, 0.75F);
        }
        draw_scaled_color_text(
            320 -
                full_text_width(EDITOR_LABEL(LABEL_BLEND_LETTER_HINT), 0.75F) /
                    2,
            HINT_Y, -2, EDITOR_LABEL(LABEL_BLEND_LETTER_HINT), 0xff000000,
            0.75F);

        {
            SpriteList **sprite = &editor_blend_cursor;
            position_sprites(*sprite, editor->picker_x, editor->picker_y, -3);
            draw_sprites(&markedit_00_set_000, editor_blend_cursor);
        }
        {
            unsigned dx;
            int large_single, single, large_double_byte, double_byte;
            char *base;

            /* the origins step LETTER_PITCH a letter. dx is LETTER_PITCH * i
             * in shifts, but i is 0 here, so dx is 0 */
            i = 0;
            dx = i << 1;
            dx += i;
            dx <<= 4;
            large_single = dx + SINGLE_LARGE_X;
            single = dx + SINGLE_X;
            large_double_byte = dx + DOUBLE_LARGE_X;
            double_byte = dx + DOUBLE_X;
            base = (char *)editor;
            while (i < editor->count) {
                EditorLetter *item = (EditorLetter *)(base + LETTERS_OFFSET);
                EditorGlyph glyph = *(EditorGlyph *)editor_blend_glyph;
                editor_write_glyph(item->code, (unsigned char *)glyph.bytes);
                if (!glyph.bytes[1]) {
                    set_text_font(1);
                    if (editor->selected == i) {
                        draw_scaled_color_text(large_single, GLYPH_LARGE_Y, -2,
                                               glyph.bytes, SELECTED_COLOR,
                                               1.5F);
                    } else if (editor->selected >= editor->count) {
                        draw_scaled_color_text(large_single, GLYPH_LARGE_Y, -2,
                                               glyph.bytes, UNSELECTED_COLOR,
                                               1.5F);
                    } else {
                        draw_text(single, GLYPH_Y, -2, glyph.bytes,
                                  UNSELECTED_COLOR);
                    }
                } else {
                    set_text_font(2);
                    if (editor->selected == i) {
                        draw_scaled_color_text(large_double_byte, GLYPH_LARGE_Y,
                                               -2, glyph.bytes, SELECTED_COLOR,
                                               1.5F);
                    } else if (editor->selected >= editor->count) {
                        draw_scaled_color_text(large_double_byte, GLYPH_LARGE_Y,
                                               -2, glyph.bytes,
                                               UNSELECTED_COLOR, 1.5F);
                    } else {
                        draw_text(double_byte, GLYPH_Y, -2, glyph.bytes,
                                  UNSELECTED_COLOR);
                    }
                }
                base += sizeof(EditorLetter);
                large_single += LETTER_PITCH;
                single += LETTER_PITCH;
                large_double_byte += LETTER_PITCH;
                double_byte += LETTER_PITCH;
                ++i;
            }
        }
    } else {
        draw_rectangle(38, 410, 104, 443, -32762, 0xffffd700, NJD_FILL);
        draw_rectangle(537, 410, 603, 443, -32762, 0xffffd700, NJD_FILL);
    }
    draw_rectangle(left, top, right, bottom, -1, OUTLINE_COLOR, 0);
}
