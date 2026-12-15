#include "save/settings.h"
#include "menu/pause_menu.h"

Task *create_pause_menu(Task *parent, int mode)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    PauseMenu *menu = (PauseMenu *)find_task(TASK_PAUSE_MENU);

    if (menu) {
        return &menu->task;
    }
#ifdef NONMATCHING
    if (!scene || (unsigned)mode > PAUSE_COMPACT) {
        return 0;
    }
#endif
    if (stage_group() == STAGE_SHIBUYA &&
        scene->selection.stage_index == SHIBUYA_TUTORIAL) {
        menu = (PauseMenu *)create_task(
            parent, (TaskCallback)update_tutorial_menu,
            (TaskCallback)draw_tutorial_menu, (TaskCallback)init_tutorial_menu,
            (TaskCallback)destroy_pause_menu, sizeof(PauseMenu),
            TASK_PAUSE_MENU, TASK_WHEN_DISABLED);
    } else {
        switch (mode) {
        case PAUSE_FULL:
            menu = (PauseMenu *)create_task(
                parent, (TaskCallback)update_pause_menu,
                (TaskCallback)draw_pause_menu, (TaskCallback)init_pause_menu,
                (TaskCallback)destroy_pause_menu, sizeof(PauseMenu),
                TASK_PAUSE_MENU, TASK_WHEN_DISABLED);
            break;
        case PAUSE_COMPACT:
            menu = (PauseMenu *)create_task(
                parent, (TaskCallback)update_compact_menu,
                (TaskCallback)draw_compact_menu,
                (TaskCallback)init_compact_menu,
                (TaskCallback)destroy_compact_menu, sizeof(PauseMenu),
                TASK_PAUSE_MENU, TASK_WHEN_DISABLED);
            break;
        }
    }
    menu->mode = mode;
    return &menu->task;
}

void init_pause_menu(PauseMenu *menu)
{
    unsigned stage;

    menu->group = pause_map_group();
    menu->state = PAUSE_START;
    menu->x = 24;
    menu->y = 356;
    menu->play_state = get_play_state();
    menu->mission_name = stage_mission_name();
    menu->choice = PAUSE_RESUME;
    menu->area = pause_map_area(menu->group);
    stage = get_stage_id();
    switch (stage) {
    case PROGRESS_SHIBUYA_1:
        menu->view = game_map_groups[menu->group][2];
        break;
    case PROGRESS_SHIBUYA_2:
        menu->view = game_map_groups[menu->group][3];
        break;
    case PROGRESS_SHIBUYA_3:
        menu->view = game_map_groups[menu->group][1];
        break;
    case PROGRESS_KOGANE_1:
        menu->view = game_map_groups[menu->group][0];
        break;
    case PROGRESS_KOGANE_2:
        menu->view = game_map_groups[menu->group][2];
        break;
    case PROGRESS_KOGANE_3:
        menu->view = game_map_groups[menu->group][1];
        break;
    case PROGRESS_BENTEN_1:
        menu->view = game_map_groups[menu->group][1];
        break;
    case PROGRESS_BENTEN_2:
        menu->view = game_map_groups[menu->group][0];
        break;
    case PROGRESS_BENTEN_3:
        menu->view = game_map_groups[menu->group][4];
        break;
    case PROGRESS_COMBO_AND_CUBE:
        menu->view = game_map_groups[menu->group][4];
        break;
    case PROGRESS_SLATE:
        menu->view = game_map_groups[menu->group][4];
        break;
    case PROGRESS_YOYO:
        menu->view = game_map_groups[menu->group][5];
        break;
    default:
        /* pause_map_area returns game_area_last's area in these play
         * states. the assignment to menu->view after this switch then picks
         * the same view again */
        if (menu->play_state == PLAY_UNUSED_7 ||
            menu->play_state == PLAY_JET_CRUSH) {
            switch (menu->group) {
            case STAGE_SHIBUYA:
                menu->view = game_map_groups[menu->group][4];
                break;
            case STAGE_KOGANE:
                menu->view = game_map_groups[menu->group][4];
                break;
            case STAGE_BENTEN:
                menu->view = game_map_groups[menu->group][5];
                break;
            }
        }
        menu->view = game_map_groups[menu->group][menu->area];
        break;
    }
    menu->parts = game_menu_parts[menu->group];
    menu->angle = 0;
    menu->frame = 0;
    menu->reserved[0] = 0;
    menu->reserved[1] = 0;
    set_pause_hud_visible(0);
    stop_vibration();
}

#include "menu/pause_input.h"
