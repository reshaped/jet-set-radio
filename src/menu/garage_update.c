#include "player/skater.h"
#include "input/input.h"
#include "save/settings.h"
#include "task/scene.h"
#include "task/factories.h"
#include "menu/garage_menu.h"

int garage_notice_seen[STORY_NOTICES];

#define CLOSE_MENU(id)                                                         \
    if ((child = find_task(id)) != 0) {                                        \
        delete_task(child);                                                    \
        return;                                                                \
    }

void update_garage_menu(Task *task)
{
    GarageMenu *menu = (GarageMenu *)task;
    Task *child;
    menu->previous_x = menu->x;
    menu->previous_y = menu->y;
    menu->x = sticks[0].x;
    menu->y = sticks[0].y;
    if (menu->selection == menu->state) {
        return;
    }

    switch (menu->state) {
    case GARAGE_START:
        if (((Scene *)find_task(TASK_SCENE))->next_task == TASK_EDITOR) {
            menu->selection = GARAGE_EDITOR;
        } else if (garage_screen != GARAGE_EDITOR &&
                   ((!garage_notice_seen[STORY_NOTICE_START] &&
                     game_settings.progress[PROGRESS_SHIBUYA_1] !=
                         MISSION_CLEARED) ||
                    (!garage_notice_seen[STORY_NOTICE_SHIBUYA_3] &&
                     game_settings.progress[PROGRESS_SHIBUYA_3] ==
                         MISSION_CLEARED &&
                     game_settings.characters[SKATER_COMBO] !=
                         SKATER_AVAILABLE) ||
                    (!garage_notice_seen[STORY_NOTICE_GRIND_SQUARE] &&
                     game_settings.progress[PROGRESS_GRIND_SQUARE] ==
                         MISSION_CLEARED &&
                     game_settings.progress[PROGRESS_SHIBUYA_4] !=
                         MISSION_CLEARED &&
                     game_settings.progress[PROGRESS_KOGANE_4] !=
                         MISSION_CLEARED &&
                     game_settings.progress[PROGRESS_BENTEN_4] !=
                         MISSION_CLEARED))) {
            menu->selection = GARAGE_NOTICE;
            menu->screen = garage_screen;
        } else {
            menu->selection = GARAGE_CAROUSEL;
            menu->screen = garage_screen;
        }
        break;
    case GARAGE_CAROUSEL:
        CLOSE_MENU(TASK_GARAGE_CAROUSEL)
        break;
    case GARAGE_STAGE_MAP:
        CLOSE_MENU(TASK_STAGE_MAP)
        if (menu->alternate_menu == 1) {
            menu->state = GARAGE_GRIND_CITY_MAP;
        }
        break;
    case GARAGE_GRIND_CITY_MAP:
        CLOSE_MENU(TASK_STAGE_MAP)
        if (menu->alternate_menu == 0) {
            menu->state = GARAGE_STAGE_MAP;
        }
        break;
    case GARAGE_SKATER_SELECT:
        CLOSE_MENU(TASK_CHARACTER_SELECT)
        break;
    case GARAGE_CHALLENGE:
        menu->new_character = 0;
        CLOSE_MENU(TASK_GARAGE_CHALLENGE)
        break;
    case GARAGE_EDITOR:
        CLOSE_MENU(TASK_EDITOR)
        break;
    case GARAGE_PASSPORT:
        CLOSE_MENU(TASK_PASSPORT)
        break;
    case GARAGE_SAVE:
        CLOSE_MENU(TASK_SAVE_MENU)
        break;
    case GARAGE_COMBO_OR_CUBE:
        CLOSE_MENU(TASK_CHARACTER_SELECT)
        break;
    case GARAGE_NOTICE:
        CLOSE_MENU(TASK_GARAGE_NOTICE)
        break;
    case GARAGE_MUSIC:
        CLOSE_MENU(TASK_GARAGE_MUSIC)
        break;
    case GARAGE_LEAVE:
        break;
    }

    switch (menu->selection) {
    case GARAGE_START:
        break;
    case GARAGE_CAROUSEL:
        create_garage_carousel(task);
        break;
    case GARAGE_STAGE_MAP:
        if (!menu->alternate_menu) {
            menu->screen = GARAGE_STAGE_MAP;
            create_stage_map_task(task);
            break;
        }
        menu->selection = GARAGE_GRIND_CITY_MAP;
        /* fall through */
    case GARAGE_GRIND_CITY_MAP:
        menu->screen = GARAGE_GRIND_CITY_MAP;
        create_garage_map_task(task);
        break;
    case GARAGE_SKATER_SELECT:
        create_character_select(task, menu->skater_select_mode);
        break;
    case GARAGE_CHALLENGE:
        if (game_settings.characters[SKATER_COMBO] == SKATER_CHALLENGER) {
            if (!game_settings.story_clear_count) {
                menu->screen = GARAGE_COMBO_OR_CUBE;
            } else {
                menu->screen = GARAGE_GRIND_CITY_MAP;
            }
        } else {
            menu->screen = GARAGE_CHALLENGE;
        }
        create_garage_challenge(task);
        break;
    case GARAGE_EDITOR:
        menu->screen = GARAGE_EDITOR;
        create_editor_menu(task);
        break;
    case GARAGE_PASSPORT:
        menu->screen = GARAGE_PASSPORT;
        create_passport_menu(task);
        break;
    case GARAGE_SAVE:
        menu->screen = GARAGE_SAVE;
        create_save_menu(task);
        break;
    case GARAGE_COMBO_OR_CUBE:
        menu->screen = GARAGE_COMBO_OR_CUBE;
        create_garage_mode_select(task);
        break;
    case GARAGE_NOTICE:
        menu->screen = GARAGE_NOTICE;
        create_garage_notice(task);
        break;
    case GARAGE_MUSIC:
        menu->screen = GARAGE_MUSIC;
        create_garage_music(task);
        break;
    case GARAGE_LEAVE:
        garage_screen = menu->screen;
        delete_task(task);
        break;
    }
    menu->state = menu->selection;
}

void draw_garage_menu(Task *task)
{
}

void destroy_garage_menu(Task *task)
{
}
