#include "event/letterbox.h"
#include "menu/retry_menu.h"
#include "menu/game_menu.h"
#include "task/stage.h"

Task *create_retry_menu(Task *parent, int mode)
{
    RetryMenu *menu;

    if (find_task(TASK_ROUTE_MARKER)) {
        delete_task(find_task(TASK_ROUTE_MARKER));
    }
    if (find_task(TASK_RETRY_MENU)) {
        return 0;
    }
    menu = (RetryMenu *)create_task(
        parent, (TaskCallback)update_retry_menu, (TaskCallback)draw_retry_menu,
        (TaskCallback)init_retry_menu, (TaskCallback)destroy_retry_menu,
        sizeof(RetryMenu), TASK_RETRY_MENU, 0);
    menu->mode = mode;
    return &menu->task;
}

#pragma opt_common_subs off
void init_retry_menu(RetryMenu *menu)
{
    unsigned offset;

    menu->state = RETRY_START;
    menu->alpha = 0;
    menu->timer = 0;
    /* nothing uses get_play_state's result */
    get_play_state();
    menu->selectable = 1;
    if (menu->selectable) {
        menu->choice = RETRY_RESTART;
    } else {
        menu->choice = RETRY_GARAGE;
    }
    color_sprites(retry_background, 0xffffff);
    color_sprites(retry_label, 0xffffff);
    /* retry_label stands at game_label_offsets[menu->choice] */
    offset = menu->choice * sizeof(SpritePoint);
    position_sprites(
        retry_label, *(float *)((char *)&game_label_offsets[0].x + offset),
        *(float *)((char *)&game_label_offsets[0].y + offset), -2.5F);
    menu->bars = ensure_menu_letterbox(&menu->task);
    set_menu_letterbox_depth(menu->bars, -0.2F);
}
