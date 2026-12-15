#ifndef JGR_EDITOR_DRAW_UI_H
#define JGR_EDITOR_DRAW_UI_H

#include "textures/interface.h"
#include "editor/editor_draw_common.h"
#include "editor/editor_message.h"
#include "text/text.h"

/* pointers in the MARKEDIT data file, which loads at markedit_buffer.
 * editor_labels_3d points to the language's strings, by LABEL_*. the sprite
 * lists draw from markedit_00_set_000 */
extern const char **editor_labels_3d;
extern SpriteList *editor_background, *editor_dialog_frame,
    *editor_keyboard_frame;
extern SpriteList *editor_keyboard_overlay, *editor_tools_frame,
    *editor_size_frame;
extern SpriteList *editor_footer_bar, *editor_brush_frame,
    *editor_brush_hints_bar;
extern SpriteList *editor_latin_grid, *editor_key_cursor_small,
    *editor_key_cursor_medium;
extern SpriteList *editor_key_cursor_wide, *editor_kana_grid,
    *editor_message_box;
extern SpriteList *editor_transform_menu, *editor_lens_menu,
    *editor_main_tools_menu;
extern SpriteList *editor_rotate_menu, *editor_tool_cursor_small,
    *editor_button_cursor_medium;
extern SpriteList *editor_button_cursor_wide, *editor_transform_buttons,
    *editor_lens_buttons;
extern SpriteList *editor_main_tools_buttons, *editor_rotate_buttons,
    *editor_lens_panel;
extern SpriteList *editor_lens_preset_0, *editor_lens_preset_3,
    *editor_lens_preset_1;
extern SpriteList *editor_lens_preset_2, *editor_latin_labels,
    *editor_kana_labels;
extern SpriteList *editor_rotate_all_highlight, *editor_select_all_highlight,
    *editor_texture_swatch_template;
extern SpriteList *editor_texture_panel, *editor_blend_panel,
    *editor_blend_letter_bar;
extern SpriteList *editor_blend_labels, *editor_blend_preview_frame,
    *editor_blend_cursor;
extern SpriteList *editor_brush_idle_panel, *editor_brush_active_panel,
    *editor_layer0_idle_icon;
extern SpriteList *editor_layer0_active_icon, *editor_layer0_hover_icon,
    *editor_layer1_idle_icon;
extern SpriteList *editor_layer1_active_icon, *editor_layer1_hover_icon,
    *editor_brush_toolbar;
extern SpriteList *editor_clear_confirm_panel, *editor_paint_cursor,
    *editor_erase_cursor;
extern SpriteList *editor_clear_confirm_labels, *editor_zoom_panel,
    *editor_zoom_cursor;
extern SpriteList *editor_lens_badge, *editor_rotate_badge,
    *graffiti_menu_background;
extern SpriteList *graffiti_size_small_label, *graffiti_size_large_label,
    *graffiti_size_xlarge_label;
extern SpriteList *graffiti_menu_frame, *graffiti_size_cursor,
    *graffiti_cell_saved;
extern SpriteList *graffiti_cell_dreamkey, *graffiti_cell_custom,
    *graffiti_cell_builtin;
extern SpriteList *graffiti_menu_labels, *editor_choice_buttons_bg,
    *editor_choice_buttons_labels;
extern SpriteList *editor_ok_button_label, *editor_scale_badge,
    *editor_size_cards;
extern SpriteList *editor_size_cursor, *editor_size_preview_frame,
    *editor_size_labels;
extern SpriteList *editor_mode_background, *editor_mode_frame,
    *editor_mode_3d_highlight;
extern SpriteList *editor_mode_2d_highlight, *editor_mode_labels,
    *editor_mode_overlay;
extern SpriteList *editor_position_badge;

typedef EditorLabel volatile *volatile EditorMessageLabels;

static inline EditorLabel editor_message_label(unsigned index)
{
#ifdef NONMATCHING
    return editor_labels_3d[index];
#else
    return (*(EditorMessageLabels *)&editor_labels_3d)[index];
#endif
}

#define EDITOR_LABEL(index) (editor_labels_3d[index])

/* the panels' text rows, in pixels. a title centers on TITLE_X at TITLE_Y.
 * hints lie at TOP_HINT_Y, under the title, and at HINT_Y, under the tag */
#define TITLE_X 368
#define TITLE_Y 34
#define TOP_HINT_Y 74
#define HINT_Y 296

/* draw the tag under the editor's camera, scaled by scale across the view */
void editor_draw_scaled_letters(Editor3D *editor, int marker_flags,
                                float scale);
/* draw the keyboard's marker on the selected letter. when selected is count,
 * the place to append, the marker stands right of the last letter */
void editor_draw_cursor(Editor3D *editor);
float njRoundOff(float value);

/* DRAW_EDITOR_SPRITES, with x, y and z evaluated into locals before list is
 * read */
#define DRAW_EDITOR_SPRITES_LOCAL(list, x, y, z)                               \
    do {                                                                       \
        float sx = (x), sy = (y), depth = (z);                                 \
        SpriteList *sprites = (list);                                          \
        TextureList *texture;                                                  \
        position_sprites(sprites, sx, sy, depth);                              \
        sprites = (list);                                                      \
        texture = &markedit_00_set_000;                                        \
        draw_sprites(texture, sprites);                                        \
    } while (0)

#define DRAW_EDITOR_SPRITES(list, x, y, depth)                                 \
    do {                                                                       \
        position_sprites((list), x, y, depth);                                 \
        draw_sprites(&markedit_00_set_000, (list));                            \
    } while (0)

static inline RenderScreen *editor_view_at(EditorScreens *screens,
                                           unsigned size)
{
    unsigned offset;
    EDITOR_VIEW_OFFSET(offset, size);
    return (RenderScreen *)((char *)screens + offset);
}

#ifdef __MWERKS__
#define VIEW_FIELD(views, field, offset)                                       \
    (*(float *)((char *)&(views).sizes[0].field + (offset)))

/* EDITOR_VIEW_OFFSET's shifts and adds as one assignment, which
 * CLIP_EDITOR_VIEW makes again before each corner */
#define CLIP_VIEW_OFFSET(offset, size)                                         \
    do {                                                                       \
        unsigned index = (size);                                               \
        (offset) = ((index << 2) + (unsigned)index) << 2;                      \
    } while (0)

#else
#define VIEW_FIELD(views, field, offset)                                       \
    ((views).sizes[(offset) / sizeof(RenderScreen)].field)
#define CLIP_VIEW_OFFSET(offset, size) ((offset) = editor_view_offset(size))
#endif

/* clip takes the corners of views.sizes[size] in 32-pixel tiles, for
 * njUserClipping. the second corner is the last tile inside the view */
#define CLIP_EDITOR_VIEW(clip, views, size)                                    \
    do {                                                                       \
        unsigned offset;                                                       \
        CLIP_VIEW_OFFSET(offset, size);                                        \
        (clip)[0].x = njRoundOff((VIEW_FIELD(views, cx, offset) -              \
                                  VIEW_FIELD(views, w, offset) * 0.5F) /       \
                                 32.0F);                                       \
        CLIP_VIEW_OFFSET(offset, size);                                        \
        (clip)[0].y = njRoundOff((VIEW_FIELD(views, cy, offset) -              \
                                  VIEW_FIELD(views, h, offset) * 0.5F) /       \
                                 32.0F);                                       \
        CLIP_VIEW_OFFSET(offset, size);                                        \
        (clip)[1].x = njRoundOff((VIEW_FIELD(views, cx, offset) +              \
                                  VIEW_FIELD(views, w, offset) * 0.5F) /       \
                                 32.0F) +                                      \
                      -1.0F;                                                   \
        CLIP_VIEW_OFFSET(offset, size);                                        \
        (clip)[1].y = njRoundOff((VIEW_FIELD(views, cy, offset) +              \
                                  VIEW_FIELD(views, h, offset) * 0.5F) /       \
                                 32.0F) +                                      \
                      -1.0F;                                                   \
    } while (0)

/* where markedit_buffer holds the sprite list editor_draw_sizes shows for
 * each tag size */
extern SpriteList **editor_size_sprites[4];

#endif
