#include "menu/character_select_draw.h"
#include "menu/selection_stats.h"

void draw_skater_stats(CharacterSelect *menu, int slot)
{
    draw_selection_stats(character_stat_positions, skater_by_slot, slot, 1);
}
