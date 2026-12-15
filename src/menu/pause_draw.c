#include "menu/pause_menu.h"
#include "hud/trick_display.h"
#include "game.h"

#pragma opt_common_subs off

void draw_pause_menu(PauseMenu *menu)
{
    char text[50], number[50];
    SpritePoint *labels;

    if (menu->state != PAUSE_START && menu->state != PAUSE_INTRO) {
        switch (menu->play_state) {
        case PLAY_JET_TECHNIQUE:
            draw_text(90, 165, -0.4F, game_menu_text[9], PAUSE_TEXT_COLOR);
            draw_text(90, 205, -0.4F, game_menu_text[10], PAUSE_TEXT_COLOR);
            break;
        case PLAY_STORY:
        case PLAY_JET_GRAFFITI:
            labels = game_menu_labels[language];
            draw_text(labels[0].x, labels[0].y, -0.4F, game_menu_text[4],
                      PAUSE_TEXT_COLOR);
            if (menu->group == STAGE_FINAL) {
                draw_text(labels[1].x, labels[1].y, -0.4F, game_menu_text[11],
                          PAUSE_TEXT_COLOR);
            } else {
                format_fullwidth(menu->remaining, number);
                sprintf(text, game_menu_text[5], number);
                draw_text(labels[1].x, labels[1].y, -0.4F, text,
                          PAUSE_TEXT_COLOR);
            }
            break;
        }
    }
    if (menu->state != PAUSE_START && menu->state != PAUSE_INTRO) {
        draw_pause_map(menu);
    }
    draw_pause_parts(menu);
}
