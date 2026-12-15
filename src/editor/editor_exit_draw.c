#include "editor/editor_message.h"
#include "editor/editor_draw_ui.h"

/* common subexpression elimination is off for editor_draw_exit, the file's
 * one function */
#pragma opt_common_subs off
void editor_draw_exit(Editor3D *editor)
{
    RenderScreen full = editor_exit_screen;
    EditorScreens views = editor_exit_views;
    EditorScreens tags = editor_exit_tags;
    EditorScreens thumbnails = editor_exit_thumbnails;
    SpritePoint clip[2];
    float x, y;
    int center, half_width;

    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767);
    DRAW_EDITOR_SPRITES(editor_dialog_frame, 0, 0, -32766);

    switch (editor->previous_mode) {
    case EDITOR_KEYS:
        CLIP_EDITOR_VIEW(clip, tags, editor->size);
        njSetScreen(editor_view_at(&tags, editor->size));
        njUserClipping(CLIP_INSIDE, clip);
        editor_draw_letters(editor, 0);
        njUserClipping(CLIP_DISABLE, clip);
        break;
    case EDITOR_BLEND: {
        RenderScreen *thumb;
        unsigned offset;
        float left, top, right, bottom, width, center_x, center_y;
        CLIP_VIEW_OFFSET(offset, editor->size);
        thumb = (RenderScreen *)((char *)&thumbnails + offset);
        width = thumb->w;
        center_x = thumb->cx;
        left = center_x - width * 0.5F;
        center_y = thumb->cy;
        top = center_y - thumb->h * 0.5F;
        right = center_x + width * 0.5F;
        bottom = center_y + thumb->h * 0.5F;
        DRAW_EDITOR_SPRITES(editor_blend_preview_frame, 0, 0, -32765.5F);
        clip[0].x = njRoundOff(left / 32.0F);
        clip[0].y = njRoundOff(top / 32.0F);
        clip[1].x = njRoundOff(right / 32.0F) + -1.0F;
        clip[1].y = njRoundOff(bottom / 32.0F) + -1.0F;
        CLIP_VIEW_OFFSET(offset, editor->size);
        njSetScreen((RenderScreen *)((char *)&thumbnails + offset));
        njUserClipping(CLIP_INSIDE, clip);
        editor_draw_scaled_letters(editor, 0, 0.75F);
        njUserClipping(CLIP_DISABLE, clip);
        draw_rectangle(left, top, right, bottom, -1, OUTLINE_COLOR, 0);
    } break;
    default:
        CLIP_EDITOR_VIEW(clip, views, editor->size);
        njSetScreen(editor_view_at(&views, editor->size));
        njUserClipping(CLIP_INSIDE, clip);
        editor_draw_letters(editor, 0);
        njUserClipping(CLIP_DISABLE, clip);
        draw_texture_buffer(editor->target, 0, preview_x[editor->size],
                            preview_y[editor->size], preview_depth[0], 32);
        draw_texture_buffer(editor->target, 1, preview_x[editor->size],
                            preview_y[editor->size], preview_depth[1], 32);
        {
            float px, py;
            py = preview_y[editor->size];
            px = preview_x[editor->size];
            draw_rectangle(px, py, px + preview_width[editor->size],
                           py + preview_height[editor->size], -1, OUTLINE_COLOR,
                           0);
        }
        break;
    }

    njSetScreen(&full);
    DRAW_EDITOR_SPRITES(editor_choice_buttons_bg, 0, 0, -32765);
    switch (editor->choice) {
    case EDITOR_YES:
        x = -237;
        y = 64;
        break;
    case EDITOR_NO:
        x = -130;
        y = 64;
        break;
#ifdef NONMATCHING
    default:
        return;
#endif
    }

    {
        unsigned color = SELECTED_COLOR;
        SpriteList *selection = editor_button_cursor_medium;
        color_sprites(selection, color);
    }
    DRAW_EDITOR_SPRITES_LOCAL(editor_button_cursor_medium, x, y, -32764);
    DRAW_EDITOR_SPRITES_LOCAL(editor_choice_buttons_labels, 0, 0, -32763);
    set_text_font(0);
    /* @bug this draws LABEL_CONFIRM_TITLE but centers it by LABEL_EXIT_TITLE's
     * width. the title sits off center unless the two are as wide. the brush's
     * exit dialog draws LABEL_EXIT_TITLE */
    draw_plain_text(TITLE_X -
                        plain_full_width(EDITOR_LABEL(LABEL_EXIT_TITLE)) / 2,
                    TITLE_Y, -2, EDITOR_LABEL(LABEL_CONFIRM_TITLE));
    half_width = plain_full_width(EDITOR_LABEL(LABEL_EXIT_LINES));
    center = 320;
    half_width /= 2;
    draw_text(center - half_width, 332, -2, EDITOR_LABEL(LABEL_EXIT_LINES),
              0xfff0f0f0);
    draw_text(320 - plain_full_width(EDITOR_LABEL(LABEL_EXIT_LINES + 1)) / 2,
              358, -2, EDITOR_LABEL(LABEL_EXIT_LINES + 1), 0xfff0f0f0);
}
