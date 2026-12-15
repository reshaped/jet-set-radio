#include "editor/editor_message.h"
#include "editor/editor_draw_ui.h"

/* common subexpression elimination is off for editor_draw_confirm, the
 * file's one function */
#pragma opt_common_subs off
void editor_draw_confirm(Editor3D *editor)
{
    RenderScreen full = editor_confirm_screen;
    EditorScreens views = editor_confirm_views;
    EditorScreens thumbnails = editor_confirm_thumbnails;
    SpritePoint clip[2];
    EditorMessage options;
#ifndef NONMATCHING
    EditorMessageLabels *labels;
#endif
    RenderScreen *thumb = editor_view_at(&thumbnails, editor->size);
    float left, center_y, right, top, bottom, width, center_x;

    center_x = thumb->cx;
    width = thumb->w;
    left = center_x - width * 0.5F;
    center_y = thumb->cy;
    top = center_y - thumb->h * 0.5F;
    right = center_x + width * 0.5F;
    bottom = center_y + thumb->h * 0.5F;
    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767.0F);
    DRAW_EDITOR_SPRITES(editor_dialog_frame, 0, 0, -32766.0F);

    switch (editor->previous_mode) {
    case EDITOR_KEYS:
        CLIP_EDITOR_VIEW(clip, views, editor->size);
        njSetScreen(editor_view_at(&views, editor->size));
        njUserClipping(CLIP_INSIDE, clip);
        editor_draw_letters(editor, 0);
        njUserClipping(CLIP_DISABLE, clip);
        break;
    case EDITOR_BLEND:
        DRAW_EDITOR_SPRITES(editor_blend_preview_frame, 0, 0, -32765.5F);
        clip[0].x = njRoundOff(left / 32.0F);
        clip[0].y = njRoundOff(top / 32.0F);
        clip[1].x = njRoundOff(right / 32.0F) + -1.0F;
        clip[1].y = njRoundOff(bottom / 32.0F) + -1.0F;
        njSetScreen(editor_view_at(&thumbnails, editor->size));
        njUserClipping(CLIP_INSIDE, clip);
        editor_draw_scaled_letters(editor, 0, 0.75F);
        njUserClipping(CLIP_DISABLE, clip);
        draw_rectangle(left, top, right, bottom, -1, OUTLINE_COLOR, 0);
        break;
    }
    njSetScreen(&full);
    set_text_font(0);
    draw_plain_text(TITLE_X -
                        plain_full_width(EDITOR_LABEL(LABEL_CONFIRM_TITLE)) / 2,
                    TITLE_Y, -2, EDITOR_LABEL(LABEL_CONFIRM_TITLE));
    options[0] = 0;
#ifdef NONMATCHING
    options[1] = editor_message_label(LABEL_CONFIRM_LINES);
    options[2] = editor_message_label(LABEL_CONFIRM_LINES + 1);
#else
    /* the original spells editor_message_label out, holding its cast in
     * labels */
    labels = (EditorMessageLabels *)&editor_labels_3d;
    options[1] = (*labels)[LABEL_CONFIRM_LINES];
    options[2] = (*labels)[LABEL_CONFIRM_LINES + 1];
#endif
    options[3] = 0;
    options[4] = 0;
    options[5] = 0;
    switch (editor->choice) {
    case EDITOR_YES:
        editor_draw_message(options, MESSAGE_LEFT);
        break;
    case EDITOR_NO:
        editor_draw_message(options, MESSAGE_RIGHT);
        break;
    }
}
