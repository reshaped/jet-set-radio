#include <assert.h>
#include "menu/character_select.h"
#include "save/settings.h"
#include "task/scene.h"

GameSettings game_settings;
Motion **garage_active_motions[GARAGE_SKATERS],
    **garage_idle_motions_a[GARAGE_SKATERS];
float garage_frames[GARAGE_SKATERS];
int slot_by_skater[GARAGE_SKATERS];
static Scene scene;

Task *find_task(int id)
{
    assert(id == TASK_SCENE);
    return &scene.task;
}

int main(void)
{
    CharacterSelect menu = {.mode = 1};
    int i;
    for (i = 0; i < GARAGE_SKATERS; ++i) {
        slot_by_skater[i] = i;
    }

    prepare_skater_list(&menu);
    assert(menu.selected_slot == 0);
    /* in the port, the rival reserves no skater from a roster of one */
    game_settings.characters[6] = 1;
    scene.selected_skater = 6;
    prepare_skater_list(&menu);
    assert(menu.selected_slot == 6);

    game_settings.characters[8] = 1;
    prepare_skater_list(&menu);
    assert(menu.selected_slot == 8);
    /* in the port, a skater ID outside the roster reserves nothing */
    scene.selected_skater = -1;
    prepare_skater_list(&menu);
    assert(menu.selected_slot == 6);

    menu.player_slot = 1;
    scene.selection.character = 8;
    prepare_skater_list(&menu);
    assert(menu.selected_slot == 6);
    scene.selection.character = GARAGE_SKATERS;
    prepare_skater_list(&menu);
    assert(menu.selected_slot == 8);
    return 0;
}
