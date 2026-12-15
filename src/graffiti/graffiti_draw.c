/* the grid's first GRAFFITI_PER_SIZE cells belong to the size's built-in
 * designs. a locked design leaves its cell empty. the card's custom, saved
 * and DreamKey designs follow in that order */
#include "save/backup.h"
#include "text/menu.h"
#include "draw/sprites.h"
#include "runtime.h"
#include "game.h"
#include "task/demo_capture.h"
#include "graffiti/graffiti_menu.h"
#include "graffiti/graffiti_overlay.h"
#include "editor/editor_draw_ui.h"
#include "vmu/lcd.h"
#include "save/settings.h"
#include "hud/digits.h"

/* editor text slots the graffiti menu draws */
enum {
    LABEL_LOADING_LINE_1 = 62,
    LABEL_LOADING_LINE_2,
    LABEL_DREAMKEY_LINE_1,
    LABEL_DREAMKEY_LINE_2,
    LABEL_TOLERANCE,
    LABEL_TOLERANCE_ZERO,
    LABEL_TOLERANCE_MAX,
    LABEL_LOAD_FAILED
};

#ifdef __MWERKS__
#define UNLOCK_OFFSET ((unsigned)&((GameSettings *)0)->graffiti)
#else
#include <stddef.h>
#define UNLOCK_OFFSET offsetof(GameSettings, graffiti)
#endif

/* the size's first unlock flag, size * GRAFFITI_PER_SIZE, spelled in shifts
 * as the original's code computes it */
#define ENTRY_BASE(size) ((((size) << 4) + (unsigned)(size)) << 1)
#define TOLERANCE_LEVEL                                                        \
    ((int)(graffiti_tolerance / (float)GRAFFITI_TOLERANCE_STEP))
enum { TOLERANCE_LEVEL_MAX = GRAFFITI_TOLERANCE_MAX / GRAFFITI_TOLERANCE_STEP };
/* the grid's top left corner, and the cursor's side and color */
#define GRID_LEFT 336
#define GRID_TOP 124
#define CELL_PITCH 26.0F
#define CURSOR_SIZE 22
#define CURSOR_COLOR 0xff00006e
/* how far the size cursor moves down for each size */
#define SIZE_CURSOR_PITCH 37.0F
/* three rows of text are centered on TEXT_CENTER_X. the first holds a design's
 * name. the other two hold its description, or the DreamKey notes */
#define TEXT_CENTER_X 464
#define TEXT_ROW_1_Y 48
#define TEXT_ROW_2_Y 76
#define TEXT_ROW_3_Y 100
#define TEXT_SCALE 0.75F
#define TEXT_Z (-2.0F)
#define TEXT_COLOR 0xff000000
/* the previews of the three sizes' designs, small first, stacked down the
 * left edge */
#define PREVIEW_LEFT 32
#define PREVIEW_TOP 32
#define PREVIEW_PITCH 144.0F
#define PREVIEW_FRAME_COLOR 0xff787878
/* the rows of the messages centered over the dimmed menu */
#define LOADING_ROW_1_Y 190
#define LOADING_ROW_2_Y 230
#define FAILED_ROW_Y 210
#define SCREEN_WIDTH 640.0F
#define MENU ((GraffitiMenu *)task)
#define BY_SIZE(field, offset) (*(int *)((char *)MENU->field + (offset)))
#define TEXT_AT(table, offset) (*(const char **)((char *)(table) + (offset)))
#define DESCRIPTION_AT(offset, row)                                            \
    (((const char **)((char *)graffiti_descriptions + (offset)))[row])

#define FIRST_LABEL(text)                                                      \
    do {                                                                       \
        int width = full_text_width(text, TEXT_SCALE);                         \
        int center = TEXT_CENTER_X;                                            \
        draw_scaled_color_text(center - width / 2, TEXT_ROW_1_Y, TEXT_Z, text, \
                               TEXT_COLOR, TEXT_SCALE);                        \
    } while (0)

#define LABEL(text, y)                                                         \
    do {                                                                       \
        int width = full_text_width(text, TEXT_SCALE);                         \
        draw_scaled_color_text(TEXT_CENTER_X - width / 2, y, TEXT_Z, text,     \
                               TEXT_COLOR, TEXT_SCALE);                        \
    } while (0)

#ifdef NONMATCHING
static inline void draw_menu_message(int id, int y)
{
    const char *text = EDITOR_LABEL(id);
    draw_plain_text((SCREEN_WIDTH - plain_full_width(text)) / 2.0F, y, -0.2F,
                    text);
}
#else
#define draw_menu_message(id, y)                                               \
    do {                                                                       \
        sprintf(buffer, EDITOR_LABEL(id));                                     \
        draw_plain_text((SCREEN_WIDTH - plain_full_width(buffer)) / 2.0F, y,   \
                        -0.2F, buffer);                                        \
    } while (0)
#endif

#define DRAW_CELL(cell, index)                                                 \
    do {                                                                       \
        x = ((index) % GRAFFITI_COLUMNS) * CELL_PITCH;                         \
        y = ((index) / GRAFFITI_COLUMNS) * CELL_PITCH;                         \
        position_sprites(*cell, x, y, -4);                                     \
        draw_sprites(&markedit_00_set_000, *cell);                             \
    } while (0)

#pragma opt_common_subs off
#pragma opt_propagation off
void draw_graffiti_menu(Task *task)
{
    unsigned i, end, offset;
    SpriteList **cell;
    unsigned preview;
    float px, py;
    float x, y;
    TextureList *textures[3];
    char line[64];

    DRAW_EDITOR_SPRITES(graffiti_menu_background, 0, 0, -10);
    DRAW_EDITOR_SPRITES(graffiti_menu_frame, 0, 0, -9);
    {
        SpriteList **cursor = &graffiti_size_cursor;
        position_sprites(*cursor, 0, (unsigned)MENU->size * SIZE_CURSOR_PITCH,
                         -8);
        draw_sprites(&markedit_00_set_000, graffiti_size_cursor);
    }
    DRAW_EDITOR_SPRITES(graffiti_menu_labels, 0, 0, -7);

    njTextureFilterMode(0);
    switch (MENU->size) {
    case GRAFFITI_SMALL:
        DRAW_EDITOR_SPRITES(graffiti_size_small_label, 0, 0, -5);
        break;
    case GRAFFITI_LARGE:
        DRAW_EDITOR_SPRITES(graffiti_size_large_label, 0, 0, -5);
        break;
    case GRAFFITI_XLARGE:
        DRAW_EDITOR_SPRITES(graffiti_size_xlarge_label, 0, 0, -5);
        break;
    }
    njTextureFilterMode(1);

    offset = UNLOCK_OFFSET;
    cell = &graffiti_cell_builtin;
    i = 0;
    do {
        unsigned size = MENU->size;
        if (((unsigned char *)&game_settings + offset)[ENTRY_BASE(size) + i]) {
            DRAW_CELL(cell, i);
        }
    } while (++i < GRAFFITI_PER_SIZE);

    offset = MENU->size * sizeof(int);
    i = GRAFFITI_PER_SIZE;
    end = GRAFFITI_PER_SIZE + BY_SIZE(custom_counts, offset);
    if (i < end) {
        cell = &graffiti_cell_custom;
        do {
            DRAW_CELL(cell, i);
        } while (++i < end);
    }

    offset = MENU->size * sizeof(int);
    end = i;
    end += BY_SIZE(save_counts, offset);
    if (i < end) {
        cell = &graffiti_cell_saved;
        do {
            DRAW_CELL(cell, i);
        } while (++i < end);
    }

    end = MENU->dreamkey_count;
    end += i;
    if (i < end) {
        cell = &graffiti_cell_dreamkey;
        do {
            DRAW_CELL(cell, i);
        } while (++i < end);
    }

    switch (MENU->state) {
    case GRAFFITI_CHOOSE_SIZE:
        break;
    case GRAFFITI_CHOOSE_ENTRY: {
        unsigned size, index;
        offset = MENU->size * sizeof(int);
        index = BY_SIZE(selected, offset);
        x = GRID_LEFT + (index % GRAFFITI_COLUMNS) * CELL_PITCH;
        y = GRID_TOP + (index / GRAFFITI_COLUMNS) * CELL_PITCH;
        draw_rectangle(x, y, x + CURSOR_SIZE, y + CURSOR_SIZE, -1, CURSOR_COLOR,
                       0);

        size = MENU->size;
        offset = size * sizeof(int);
        index = BY_SIZE(selected, offset);
        if (index < GRAFFITI_PER_SIZE) {
            unsigned id = ENTRY_BASE(size);
            id += index;
            if (game_settings.graffiti[id] == 1) {
                unsigned name_offset, text_offset;
                set_text_font(1);
                name_offset = id * sizeof(char *);
                FIRST_LABEL(TEXT_AT(graffiti_names, name_offset));
                text_offset = id * sizeof(*graffiti_descriptions);
                LABEL(DESCRIPTION_AT(text_offset, 0), TEXT_ROW_2_Y);
                LABEL(DESCRIPTION_AT(text_offset, 1), TEXT_ROW_3_Y);
            }
        } else {
            unsigned total;
            int count;
            total = BY_SIZE(custom_counts, offset);
            total += GRAFFITI_PER_SIZE;
            count = BY_SIZE(save_counts, offset);
            total += count;
            if (index < total) {
                if (index == BY_SIZE(confirmed_selection, offset)) {
                    set_text_font(1);
                    FIRST_LABEL(MENU->labels[0]);
                    LABEL(MENU->labels[1], TEXT_ROW_2_Y);
                    LABEL(MENU->labels[2], TEXT_ROW_3_Y);
                }
            } else if (index < MENU->dreamkey_count + total) {
                char number[8];
                set_text_font(1);
                {
                    unsigned label_offset =
                        LABEL_DREAMKEY_LINE_1 * sizeof(char *);
                    int width = full_text_width(
                        TEXT_AT(editor_labels_3d, label_offset), TEXT_SCALE);
                    int center = TEXT_CENTER_X;
                    draw_scaled_color_text(center - width / 2, TEXT_ROW_1_Y,
                                           TEXT_Z,
                                           EDITOR_LABEL(LABEL_DREAMKEY_LINE_1),
                                           TEXT_COLOR, TEXT_SCALE);
                }
                {
                    unsigned label_offset =
                        LABEL_DREAMKEY_LINE_2 * sizeof(char *);
                    int width = full_text_width(
                        TEXT_AT(editor_labels_3d, label_offset), TEXT_SCALE);
                    draw_scaled_color_text(TEXT_CENTER_X - width / 2,
                                           TEXT_ROW_2_Y, TEXT_Z,
                                           EDITOR_LABEL(LABEL_DREAMKEY_LINE_2),
                                           TEXT_COLOR, TEXT_SCALE);
                }
                if (graffiti_drop_background == 1) {
                    if (language == LANGUAGE_JAPANESE) {
                        format_fullwidth(TOLERANCE_LEVEL, number);
                    } else {
                        sprintf(number, graffiti_number_format,
                                TOLERANCE_LEVEL);
                    }
                    if (TOLERANCE_LEVEL == TOLERANCE_LEVEL_MAX) {
                        sprintf(line, EDITOR_LABEL(LABEL_TOLERANCE_MAX),
                                number);
                    } else {
                        sprintf(line, EDITOR_LABEL(LABEL_TOLERANCE), number);
                    }
                    LABEL(line, TEXT_ROW_3_Y);
                } else {
                    if (language == LANGUAGE_JAPANESE) {
                        format_fullwidth(TOLERANCE_LEVEL, number);
                    } else {
                        sprintf(number, graffiti_number_format,
                                TOLERANCE_LEVEL);
                    }
                    sprintf(line, EDITOR_LABEL(LABEL_TOLERANCE_ZERO), number);
                    LABEL(line, TEXT_ROW_3_Y);
                }
            }
        }
        break;
    }
    }

    textures[0] = capture_a;
    textures[1] = capture_b;
    textures[2] = capture_c;
    preview = 0;
    do {
        px = PREVIEW_LEFT;
        py = PREVIEW_TOP + preview * PREVIEW_PITCH;
        if (MENU->load_done || !MENU->load_failed) {
            draw_rectangle(px, py, px + preview_width[preview],
                           py + preview_height[preview], -1,
                           PREVIEW_FRAME_COLOR, 0);
        }
        if (textures[preview]) {
            njSetTexture(textures[preview]);
            njSetTextureNum(0);
            draw_rectangle(px, py, px + preview_width[preview],
                           py + preview_height[preview], -2, -1,
                           NJD_USE_TEXTURE | NJD_TRANSPARENT | NJD_FILL);
        }
    } while (++preview < 3);

    set_lcd_mode(LCD_DEFAULT);
    if (!MENU->load_done) {
        unsigned offset = MENU->size * sizeof(int);
        unsigned selected = BY_SIZE(selected, offset);
        int count = BY_SIZE(builtin_counts, offset);
        if (selected < count) {
            if (find_task(TASK_TEXTURE_TRANSITION)) {
                return;
            }
        } else if (((GraffitiReader *)graffiti_reader)->done != 1) {
            OverlayColors colors = graffiti_dim_colors;
            OverlayPoints points = graffiti_dim_points;
            Polygon2D polygon;
#ifndef NONMATCHING
            char buffer[64];
#endif
            polygon.points = points.values;
            polygon.colors = colors.values;
            polygon.uv = 0;
            njDrawPolygon2D(&polygon, 4, -1, 96);
            draw_menu_message(LABEL_LOADING_LINE_1, LOADING_ROW_1_Y);
            draw_menu_message(LABEL_LOADING_LINE_2, LOADING_ROW_2_Y);
            set_lcd_mode(LCD_LOADING);
            return;
        }
    }
    if (MENU->load_failed) {
        OverlayColors colors = graffiti_alt_dim_colors;
        OverlayPoints points = graffiti_alt_dim_points;
        Polygon2D polygon;
#ifndef NONMATCHING
        char buffer[64];
#endif
        polygon.points = points.values;
        polygon.colors = colors.values;
        polygon.uv = 0;
        njDrawPolygon2D(&polygon, 4, -1, 96);
        draw_menu_message(LABEL_LOAD_FAILED, FAILED_ROW_Y);
        set_lcd_mode(LCD_ERROR);
    }
}
