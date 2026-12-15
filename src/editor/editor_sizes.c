#include "editor/editor_draw_ui.h"
#include "editor/editor_menu.h"

#define CARD_PITCH 131.0F /* the size cards' pitch, in pixels */

typedef struct {
    SpriteList **items[3];
} SizeSprites;

/* common subexpression elimination and copy propagation are off for
 * editor_draw_sizes, the file's one function */
#pragma opt_common_subs off
#pragma opt_propagation off
void editor_draw_sizes(EditorMenu *menu)
{
    float x, y;
    SizeSprites labels = *(SizeSprites *)editor_size_sprites;

    {
        SpriteList **slot = &editor_background;
        position_sprites(*slot, 0, 0, -32767);
        draw_sprites(&markedit_00_set_000, editor_background);
    }
    DRAW_EDITOR_SPRITES_LOCAL(editor_size_frame, 0, 0, -32766);
    DRAW_EDITOR_SPRITES_LOCAL(editor_size_cards, 0, 0, -32765);
    {
        SpriteList *sprite = editor_size_cursor;
        position_sprites(sprite, menu->size_choice * CARD_PITCH, 0, -32764);
        sprite = editor_size_cursor;
        draw_sprites(&markedit_00_set_000, sprite);
    }
    {
        SpriteList **slot = &editor_size_labels;
        position_sprites(*slot, 0, 0, -32763);
        draw_sprites(&markedit_00_set_000, editor_size_labels);
    }
    DRAW_EDITOR_SPRITES_LOCAL(editor_footer_bar, 0, 0, -3);
    DRAW_EDITOR_SPRITES_LOCAL(editor_size_preview_frame, 0, 0, -5);
    position_sprites(*labels.items[menu->size_choice], 0, 0, -3);
    draw_sprites(&markedit_00_set_000, *labels.items[menu->size_choice]);

    set_text_font(0);
    draw_plain_text(TITLE_X - plain_full_width(EDITOR_LABEL(LABEL_SIZE)) / 2,
                    TITLE_Y, -2, EDITOR_LABEL(LABEL_SIZE));
    set_text_font(1);
    draw_scaled_color_text(
        320 - full_text_width(EDITOR_LABEL(LABEL_SIZE_HINT), 0.75F) / 2, HINT_Y,
        -2, EDITOR_LABEL(LABEL_SIZE_HINT), 0xff000000, 0.75F);
    y = preview_y[menu->size_choice];
    x = preview_x[menu->size_choice];
    draw_rectangle(x, y, x + preview_width[menu->size_choice],
                   y + preview_height[menu->size_choice], -1, OUTLINE_COLOR, 0);
}
