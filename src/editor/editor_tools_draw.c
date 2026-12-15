#include "editor/editor_views.h"
#include "runtime.h"
#include "draw/sprites.h"
#include "editor/editor_draw_ui.h"
#include "editor/editor_glyph.h"
#include "hud/digits.h"

/* the texture panel's swatches lie in two sheets of SWATCH_CELLS */
#define SWATCH_COLUMNS 8
#define SWATCH_CELLS (SWATCH_COLUMNS * SWATCH_COLUMNS)
/* njDrawPolygon2D's attributes for a textured fill */
#define TEXTURED_FILL (NJD_USE_TEXTURE | NJD_FILL)

#define DRAW_HIGHLIGHT(list, active)                                           \
    do {                                                                       \
        if (active) {                                                          \
            color_sprites((list), SELECTED_COLOR);                             \
            DRAW_EDITOR_SPRITES(list, 0, 0, -32764);                           \
        } else {                                                               \
            color_sprites((list), UNSELECTED_COLOR);                           \
            DRAW_EDITOR_SPRITES(list, 0, 0, -32764);                           \
        }                                                                      \
    } while (0)

/* copy propagation and common subexpression elimination are off from here to
 * the file's end */
#pragma opt_propagation off
#pragma opt_common_subs off

static inline void draw_tool_glyph(Editor3D *editor, unsigned i, char *text,
                                   int big_x, int normal_x)
{
    if (editor->selected == i) {
        draw_scaled_color_text(big_x, GLYPH_LARGE_Y, -2, text, SELECTED_COLOR,
                               1.5F);
    } else if (editor->selected >= editor->count) {
        draw_scaled_color_text(big_x, GLYPH_LARGE_Y, -2, text, UNSELECTED_COLOR,
                               1.5F);
    } else {
        draw_text(normal_x, GLYPH_Y, -2, text, UNSELECTED_COLOR);
    }
}

void editor_draw_tools(Editor3D *editor)
{
    RenderScreen full = editor_tools_screen;
    EditorScreens views = editor_tools_views;
    SpritePoint clip[2];
    const char *title = 0, *hint = 0;
    SpriteList *menu, *buttons;
    /* letter 0's x in the glyph strip, or -1 where the panel has none. the EU
     * and JP releases place the strip by font, and only test it */
    int strip_x, marker_flags;
    unsigned i;

    CLIP_EDITOR_VIEW(clip, views, editor->size);
    njSetScreen(editor_view_at(&views, editor->size));
    njUserClipping(CLIP_INSIDE, clip);
    switch (editor->mode) {
    case EDITOR_LENS:
    case EDITOR_TEXTURE:
        marker_flags = 0;
        break;
    default:
        marker_flags = DRAW_MARKER;
    }
    editor_draw_letters(editor, marker_flags);
    njUserClipping(CLIP_DISABLE, clip);
    njSetScreen(&full);
    DRAW_EDITOR_SPRITES(editor_background, 0, 0, -32767);
    DRAW_EDITOR_SPRITES(editor_tools_frame, 0, 0, -32766);
    switch (editor->cursor_width) {
    case EDITOR_CURSOR_SMALL:
        color_sprites(editor_tool_cursor_small, SELECTED_COLOR);
        DRAW_EDITOR_SPRITES(editor_tool_cursor_small, editor->cursor_x,
                            editor->cursor_y, -32764);
        break;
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

    switch (editor->mode) {
    case EDITOR_TOOLS:
        menu = editor_main_tools_menu;
        buttons = editor_main_tools_buttons;
        switch (editor->cursor) {
        case TOOL_MOVE:
            title = EDITOR_LABEL(LABEL_MOVE);
            break;
        case TOOL_SCALE:
            title = EDITOR_LABEL(LABEL_SCALE);
            break;
        case TOOL_ROTATE:
            title = EDITOR_LABEL(LABEL_ROTATE);
            break;
        case TOOL_LENS:
            title = EDITOR_LABEL(LABEL_LENS);
            break;
        case TOOL_TEXTURE:
            title = EDITOR_LABEL(LABEL_TEXTURE);
            break;
        case TOOL_BRUSH:
            title = EDITOR_LABEL(LABEL_BRUSH);
            break;
        case TOOL_BACK:
            title = EDITOR_LABEL(LABEL_TOOLS_BACK);
            break;
        case TOOL_SAVE:
            title = EDITOR_LABEL(LABEL_SAVE);
            break;
        }
        hint = EDITOR_LABEL(LABEL_TOOL_HINT);
        strip_x = -1;
        break;
    case EDITOR_POSITION:
        draw_sprites(&markedit_00_set_000, editor_position_badge);
        menu = editor_transform_menu;
        buttons = editor_transform_buttons;
        title = EDITOR_LABEL(LABEL_MOVE);
        hint = EDITOR_LABEL(LABEL_TRANSFORM_HINT);
        strip_x = 160;
        break;
    case EDITOR_SCALE:
        draw_sprites(&markedit_00_set_000, editor_scale_badge);
        menu = editor_transform_menu;
        buttons = editor_transform_buttons;
        title = EDITOR_LABEL(LABEL_SCALE);
        hint = EDITOR_LABEL(LABEL_TRANSFORM_HINT);
        strip_x = 160;
        break;
    case EDITOR_ROTATE:
        draw_sprites(&markedit_00_set_000, editor_rotate_badge);
        menu = editor_rotate_menu;
        buttons = editor_rotate_buttons;
        title = EDITOR_LABEL(LABEL_ROTATE);
        hint = EDITOR_LABEL(LABEL_TRANSFORM_HINT);
        strip_x = 192;
        break;
    case EDITOR_LENS:
        draw_sprites(&markedit_00_set_000, editor_lens_badge);
        menu = editor_lens_menu;
        buttons = editor_lens_buttons;
        title = EDITOR_LABEL(LABEL_LENS);
        hint = EDITOR_LABEL(LABEL_LENS_HINT);
        DRAW_EDITOR_SPRITES(editor_lens_panel, 0, 0, -2);
        if (editor->cursor >= TOOL_FIRST_PRESET &&
            editor->cursor < TOOL_LENS_END) {
            switch (editor->lens) {
            case 0:
                DRAW_EDITOR_SPRITES(editor_lens_preset_0, 0, 0, -1);
                break;
            case 1:
                DRAW_EDITOR_SPRITES(editor_lens_preset_1, 0, 0, -1);
                break;
            case 2:
                DRAW_EDITOR_SPRITES(editor_lens_preset_2, 0, 0, -1);
                break;
            case 3:
                DRAW_EDITOR_SPRITES(editor_lens_preset_3, 0, 0, -1);
                break;
            }
        }
        strip_x = -1;
        break;
    case EDITOR_TEXTURE:
        menu = editor_main_tools_menu;
        buttons = editor_main_tools_buttons;
        title = EDITOR_LABEL(LABEL_TEXTURE);
        hint = EDITOR_LABEL(LABEL_TEXTURE_HINT);
        strip_x = -1;
        break;
    default:
        menu = editor_transform_menu;
        buttons = editor_transform_buttons;
        strip_x = -1;
        break;
    }

    if (editor->mode != EDITOR_TOOLS) {
        color_sprites(editor_tool_cursor_small, DISABLED_COLOR);
        if (editor->mode != EDITOR_POSITION) {
            DRAW_EDITOR_SPRITES(editor_tool_cursor_small, 0, 0, -32764);
        }
        if (editor->mode != EDITOR_SCALE) {
            DRAW_EDITOR_SPRITES(editor_tool_cursor_small, TOOL_SCALE_X, 0,
                                -32764);
        }
        if (editor->mode != EDITOR_ROTATE) {
            DRAW_EDITOR_SPRITES(editor_tool_cursor_small, TOOL_ROTATE_X, 0,
                                -32764);
        }
        if (editor->mode != EDITOR_LENS) {
            DRAW_EDITOR_SPRITES(editor_tool_cursor_small, TOOL_LENS_X, 0,
                                -32764);
        }
        if (editor->mode != EDITOR_TEXTURE) {
            DRAW_EDITOR_SPRITES(editor_tool_cursor_small, TOOL_TEXTURE_X, 0,
                                -32764);
        }
        color_sprites(editor_button_cursor_wide, DISABLED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_wide, 0, 0, -32764);
        color_sprites(editor_button_cursor_medium, DISABLED_COLOR);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, 0, 0, -32764);
        DRAW_EDITOR_SPRITES(editor_button_cursor_medium, BUTTON_PITCH, 0,
                            -32764);
    }
    position_sprites(menu, 0, 0, -32765);
    draw_sprites(&markedit_00_set_000, menu);
    position_sprites(buttons, 0, 0, -32763);
    draw_sprites(&markedit_00_set_000, buttons);
    DRAW_EDITOR_SPRITES(editor_footer_bar, 0, 0, -3);

    set_text_font(0);
    if (title) {
        draw_plain_text(TITLE_X - plain_full_width(title) / 2, TITLE_Y, -2,
                        title);
    }
    set_text_font(1);
    if (hint) {
        draw_scaled_color_text(320 - full_text_width(hint, 0.75F) / 2, HINT_Y,
                               -2, hint, 0xff000000, 0.75F);
    }

    switch (editor->mode) {
    case EDITOR_POSITION:
    case EDITOR_SCALE:
    case EDITOR_ROTATE:
        if (editor->cursor != TOOL_RESET) {
            draw_scaled_color_text(96, TOP_HINT_Y, -2,
                                   EDITOR_LABEL(LABEL_TOOL_SELECTION),
                                   0xfff0f0f0, 0.75F);
        }
        break;
    case EDITOR_TEXTURE: {
        Sprite *sprite = &editor_texture_swatch_template->sprites[1];
        Polygon2D polygon;
        SpritePoint points[4];
        unsigned colors[4];
        UV uv[4];
        char label[16], number[16];
        unsigned index;
        int texture;
        short u, v;
        DRAW_EDITOR_SPRITES(editor_texture_panel, 0, 0, -3);
        /* a swatch is u1 * 256 by v1 * 256 in UV units. the first sheet holds
         * texture_index 1 to 64, and the second 65 to 127. texture 0 takes the
         * second's last cell, 7 swatches in on each axis: 1792 is 7 * 256 */
        index = editor->texture_index;
        if (index == 0) {
            texture = sprite->texture + 1;
            u = sprite->u1 * 1792.0F;
            v = sprite->v1 * 1792.0F;
        } else if (index <= SWATCH_CELLS) {
            texture = sprite->texture;
            index -= 1;
            u = sprite->u1 * 256.0F * (index % SWATCH_COLUMNS);
            v = sprite->v1 * 256.0F * (index / SWATCH_COLUMNS);
        } else {
            texture = sprite->texture + 1;
            index -= SWATCH_CELLS + 1;
            u = sprite->u1 * 256.0F * (index % SWATCH_COLUMNS);
            v = sprite->v1 * 256.0F * (index / SWATCH_COLUMNS);
        }
        {
            TextureList *list = &markedit_00_set_000;
            unsigned texture_number = texture;
            njSetTexture(list);
            njSetTextureNum(texture_number);
        }
        polygon.points = points;
        points[0].x = sprite->x;
        points[0].y = sprite->y;
        points[1].x = sprite->x + sprite->width;
        points[1].y = points[0].y;
        points[2].x = points[1].x;
        points[2].y = sprite->y + sprite->height;
        points[3].x = points[0].x;
        points[3].y = points[2].y;
        polygon.colors = colors;
        colors[0] = -1;
        colors[1] = -1;
        colors[2] = -1;
        colors[3] = -1;
        polygon.uv = uv;
        uv[0].u = u;
        uv[0].v = v;
        uv[1].u = u + sprite->u1 * 256.0F;
        uv[1].v = uv[0].v;
        uv[2].u = uv[1].u;
        uv[2].v = v + sprite->v1 * 256.0F;
        uv[3].u = uv[0].u;
        uv[3].v = uv[2].v;
        polygon.count = 4;
        njDrawPolygon2D(&polygon, 4, -2, TEXTURED_FILL);
        set_text_font(0);
        format_fullwidth(editor->texture_index + 1, number);
        sprintf(label, editor_number_format, number);
        draw_text(320 - plain_full_width(label) / 2, 400, -2, label,
                  0xfff0f0f0);
    } break;
    }
    if (strip_x >= 0) {
        DRAW_HIGHLIGHT(editor_select_all_highlight,
                       editor->cursor == TOOL_WORD);
        if (editor->mode == EDITOR_ROTATE) {
            DRAW_HIGHLIGHT(editor_rotate_all_highlight,
                           editor->cursor == TOOL_ALL_ROTATIONS);
        }

        set_text_font(2);
        {
            unsigned dx;
            char *base;
#if defined(JGR_EU) || defined(JGR_JP)
            int latin_big_x, latin_normal_x;
#endif
            int big_x, normal_x;

            /* the selected letter's glyph is drawn half again as large, 12
             * pixels up and left. while selected is at or past count, every
             * glyph is. the origins step LETTER_PITCH a letter. dx is
             * LETTER_PITCH * i in shifts, but i is 0 here, so dx is 0 */
            i = 0;
            dx = i << 1;
            dx += i;
            dx <<= 4;
#if defined(JGR_EU) || defined(JGR_JP)
            latin_big_x = SINGLE_LARGE_X + dx;
            latin_normal_x = SINGLE_X + dx;
            big_x = DOUBLE_LARGE_X + dx;
            normal_x = DOUBLE_X + dx;
#else
            big_x = strip_x - 12 + dx;
            normal_x = strip_x + dx;
#endif
            base = (char *)editor;
            while (i < editor->count) {
                EditorLetter *letter = (EditorLetter *)(base + LETTERS_OFFSET);
                EditorGlyph glyph = *(EditorGlyph *)editor_tools_glyph;
                editor_write_glyph(letter->code, (unsigned char *)glyph.bytes);
#if defined(JGR_EU) || defined(JGR_JP)
                if (glyph.bytes[1] == 0) {
                    set_text_font(1);
                    draw_tool_glyph(editor, i, glyph.bytes, latin_big_x,
                                    latin_normal_x);
                } else {
                    set_text_font(2);
                    draw_tool_glyph(editor, i, glyph.bytes, big_x, normal_x);
                }
#else
                draw_tool_glyph(editor, i, glyph.bytes, big_x, normal_x);
#endif
                base += sizeof(EditorLetter);
#if defined(JGR_EU) || defined(JGR_JP)
                latin_big_x += LETTER_PITCH;
                latin_normal_x += LETTER_PITCH;
#endif
                big_x += LETTER_PITCH;
                normal_x += LETTER_PITCH;
                ++i;
            }
        }
    }
    editor_draw_target(editor);
}
