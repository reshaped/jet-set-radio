#include "menu/garage_assets.h"
#include "textures/interface.h"
#include "menu/character_select_draw.h"
#include "event/letterbox.h"
#include "draw/sprites.h"

void draw_skater_panels(CharacterSelect *menu, int left, int current, int right)
{
    Bar bar;
    SpriteList *heading;

    if (!find_task(TASK_LETTERBOX)) {
        return;
    }
    get_letterbox_bar(&bar, LETTERBOX_TOP);
    switch (menu->player_slot) {
    case 1:
        heading = garage_second_heading;
        break;
    default:
        heading = garage_heading;
        break;
    }
    if (heading) {
        position_sprites(heading, 0, bar.height - bar.limit, -0.5F);
        draw_sprites(&garage_00_set_000, heading);
    }
    position_sprites(garage_borders, 0, bar.height - bar.limit, -0.8F);
    draw_sprite(&garage_00_set_000, garage_borders, 0);
    position_sprites(garage_borders, 0, bar.limit - bar.height, -0.8F);
    draw_sprite(&garage_00_set_000, garage_borders, 1);
    position_sprites(garage_footer, 0, bar.limit - bar.height, -0.6F);
    draw_sprites(&garage_00_set_000, garage_footer);
    if (character_panels[current]) {
        position_sprites(*character_panels[current], 0, bar.limit - bar.height,
                         -0.5F);
        draw_sprites(&garage_00_set_000, *character_panels[current]);
    }
    if (character_labels[left]) {
        position_sprites(*character_labels[left], 0, bar.limit - bar.height,
                         -0.5F);
        draw_sprites(&garage_00_set_000, *character_labels[left]);
    }
    if (character_labels[right]) {
        float dx = garage_right_anchor->sprites[0].x -
                   (*character_labels[right])->sprites[0].x;
        position_sprites(*character_labels[right], dx, bar.limit - bar.height,
                         -0.5F);
        draw_sprites(&garage_00_set_000, *character_labels[right]);
    }
}
