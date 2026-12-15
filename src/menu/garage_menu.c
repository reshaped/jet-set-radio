#include "player/skater.h"
#include "sound/music.h"
#include "menu/garage_menu.h"
#include "save/settings.h"

int set_garage_selection(int selection)
{
    GarageMenu *menu = (GarageMenu *)find_task(TASK_GARAGE);
    if (menu) {
        menu->selection = selection;
        return 1;
    }
    return 0;
}

int play_garage_sound(int bank, int sound)
{
    GarageMenu *menu = (GarageMenu *)find_task(TASK_GARAGE);
    if (menu) {
        menu->sound = play_effect(9, 0, 0, bank, sound, -1);
        return 1;
    }
    return 0;
}

unsigned garage_stick_pressed(unsigned mask)
{
    GarageMenu *menu = (GarageMenu *)find_task(TASK_GARAGE);
    unsigned directions = 0;
    float threshold = 63.5F;
    if (menu) {
        if ((mask & PAD_RIGHT) && menu->previous_x < threshold &&
            menu->x >= threshold) {
            directions |= PAD_RIGHT;
        }
        if ((mask & PAD_LEFT) && menu->previous_x > -threshold &&
            menu->x <= -threshold) {
            directions |= PAD_LEFT;
        }
        if ((mask & PAD_DOWN) && menu->previous_y < threshold &&
            menu->y >= threshold) {
            directions |= PAD_DOWN;
        }
        if ((mask & PAD_UP) && menu->previous_y > -threshold &&
            menu->y <= -threshold) {
            directions |= PAD_UP;
        }
    }
    return directions;
}

int garage_stick_held(unsigned mask)
{
    GarageMenu *menu = (GarageMenu *)find_task(TASK_GARAGE);
    unsigned directions = 0;
    float threshold = 63.5F;
    if (menu) {
        if ((mask & PAD_RIGHT) && menu->x >= threshold) {
            directions |= PAD_RIGHT;
        }
        if ((mask & PAD_LEFT) && menu->x <= -threshold) {
            directions |= PAD_LEFT;
        }
        if ((mask & PAD_DOWN) && menu->y >= threshold) {
            directions |= PAD_DOWN;
        }
        if ((mask & PAD_UP) && menu->y <= -threshold) {
            directions |= PAD_UP;
        }
    }
    return directions;
}

#pragma opt_propagation off
void init_garage_menu(Task *task)
{
    GarageMenu *menu = (GarageMenu *)task;
    int i;
    menu->state = GARAGE_START;
    menu->selection = -1;
    menu->return_mode = GARAGE_RETURN_NONE;
    menu->sound = 0;
    menu->x = 0;
    menu->previous_x = 0;
    menu->y = 0;
    menu->previous_y = 0;
    select_garage_music();
    if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED &&
        game_settings.characters[SKATER_COMBO] == SKATER_AVAILABLE &&
        game_settings.progress[PROGRESS_GRIND_SQUARE] != MISSION_CLEARED) {
        menu->alternate_menu = 1;
    } else {
        menu->alternate_menu = 0;
    }
    menu->new_character = 0;
    for (i = 0; i < GARAGE_SKATERS; ++i) {
        if (game_settings.characters[i] == SKATER_CHALLENGER) {
            menu->new_character = 1;
            break;
        }
    }
}
