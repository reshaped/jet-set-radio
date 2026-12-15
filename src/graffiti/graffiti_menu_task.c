#include "task/factories.h"
#include "graffiti/graffiti_menu.h"
#include "save/settings.h"
#include "task/stage.h"

#ifdef NONMATCHING
static void init_graffiti_menu_cb(Task *task)
{
    init_graffiti_menu((GraffitiMenu *)task);
}
#endif

Task *create_graffiti_menu(Task *parent)
{
#ifdef NONMATCHING
    return create_task(parent, update_graffiti_menu, draw_graffiti_menu,
                       init_graffiti_menu_cb, destroy_graffiti_menu,
                       sizeof(GraffitiMenu), TASK_GRAFFITI_MENU, 0);
#else
    return create_task(parent, update_graffiti_menu, draw_graffiti_menu,
                       (TaskCallback)init_graffiti_menu, destroy_graffiti_menu,
                       sizeof(GraffitiMenu), TASK_GRAFFITI_MENU, 0);
#endif
}

#pragma opt_propagation off
void init_graffiti_menu(GraffitiMenu *menu)
{
    GameSettings *settings;
    int count = GRAFFITI_PER_SIZE;
    int i, small = 0, large = 0, xlarge = 0;

    menu->size = 0;
    menu->selected[0] = 0;
    menu->selected[1] = 0;
    menu->selected[2] = 0;
    /* the original counts each size's unlocked designs and never reads the
     * counts. every size gets all GRAFFITI_PER_SIZE cells */
    for (i = 0; i < count; ++i) {
        if (game_settings.graffiti[i] == 1) {
            ++small;
        }
        if (game_settings.graffiti[i + GRAFFITI_PER_SIZE] == 1) {
            ++large;
        }
        if (game_settings.graffiti[i + 2 * GRAFFITI_PER_SIZE] == 1) {
            ++xlarge;
        }
        menu->builtin_counts[0] = count;
        menu->builtin_counts[1] = count;
        menu->builtin_counts[2] = count;
    }

    menu->custom_counts[0] = 0;
    menu->custom_counts[1] = 0;
    menu->custom_counts[2] = 0;
    menu->selected[0] = game_settings.selected_graffiti[0];
    menu->selected[1] = game_settings.selected_graffiti[1];
    menu->selected[2] = game_settings.selected_graffiti[2];
    settings = &game_settings;
    menu->confirmed_selection[0] = settings->selected_graffiti[0];
    menu->confirmed_selection[1] = settings->selected_graffiti[1];
    menu->confirmed_selection[2] = settings->selected_graffiti[2];

    menu->labels[0][0] = 0;
    menu->labels[1][0] = 0;
    menu->labels[2][0] = 0;
    menu->load_done = 1;
    prepare_transition(TEXTURE_ALL);
    menu->drive = 0;
    if (start_graffiti_scan(menu->drive)) {
        menu->state = GRAFFITI_SCAN;
    } else {
        menu->state = GRAFFITI_CHOOSE_SIZE;
    }
}
