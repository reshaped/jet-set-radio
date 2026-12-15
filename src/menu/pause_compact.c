#include "timing.h"
#include "menu/pause_menu.h"
#include "hud/trick_display.h"
#include "sound/playback.h"
#include "stages/stage_targets.h"
#include "task/queue.h"
#include "input/input.h"
#include "player/player.h"

void init_compact_menu(PauseMenu *menu)
{
    int group = pause_map_group();

    menu->state = PAUSE_START;
    menu->x = 24;
    menu->y = 356;
    menu->play_state = get_play_state();
    menu->mission_name = stage_mission_name();
    if (get_stage_id()) {
        menu->choice = PAUSE_RESUME;
    } else {
        menu->choice = PAUSE_BALANCE;
    }
    menu->area = pause_map_area(group);
    menu->view = game_map_groups[group][game_map_defaults[group]];
    menu->parts = game_compact_parts[group];
    menu->angle = 0;
    menu->frame = 0;
    menu->reserved[0] = 0;
    menu->reserved[1] = 0;
#ifdef NONMATCHING
    menu->group = group;
    menu->remaining = 0;
    menu->points_to_goal = 0;
#endif
    compact_fade = (FadeTask *)find_task(TASK_FADE);
    if (compact_fade) {
        uncover_screen();
    }
}

void update_compact_menu(PauseMenu *menu)
{
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    Task *targets;
    Player *player;
    int *goal;

    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(10, 5);
    njCnkSetEasyLightColor(1, 1, 1);
    menu->angle += 0x71c;
    ++menu->frame;
    switch (menu->state) {
    case PAUSE_START:
        menu->frame = 0;
        menu->state = PAUSE_INTRO;
        break;
    case PAUSE_INTRO:
        if (menu->frame >= PAUSE_CYCLE) {
            targets = find_task(TASK_STAGE);
            if (targets) {
                menu->remaining = required_target_total(targets) -
                                  stage_required_completed(targets);
            }
            goal = stage_rank_thresholds();
            player = (Player *)find_task(TASK_PLAYER);
            if (player && goal) {
                menu->points_to_goal = *goal - player->stage_progress;
            }
            menu->state = PAUSE_CHOOSE;
        }
        break;
    case PAUSE_CHOOSE:
        find_task(TASK_PLAY);
        if ((buttons[0].pressed & PAD_START) || (buttons[0].pressed & PAD_B) ||
            (buttons[0].pressed & PAD_A)) {
            cover_screen();
            fade_screen(0xffffffff, -(SCREEN_FADE_STEP * MOTION_STEP));
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            request_enable = 1;
            delete_task(&menu->task);
            lower_master_volume(0);
        }
        break;
    }
    compact_length = sticks[0].length;
    compact_previous_angle = angle;
    compact_previous_length = length;
}

#pragma opt_common_subs off

void draw_compact_menu(PauseMenu *menu)
{
#if !defined(JGR_EU) && !defined(JGR_JP)
    char text[50], number[50];
#endif
    struct Colors {
        unsigned color[4];
    };
    struct Points {
        SpritePoint point[4];
    };
    struct Colors colors;
    struct Points points;
    Polygon2D polygon;
#if defined(JGR_EU) || defined(JGR_JP)
    draw_pause_menu(menu);
#else
    int state = menu->play_state;

    if (state == PLAY_STORY || (unsigned)state - 1 <= 1) {
        if (menu->state != PAUSE_START && menu->state != PAUSE_INTRO) {
            switch (state) {
            case PLAY_JET_TECHNIQUE:
                draw_text(90, 165, -0.4F, game_menu_text[9], PAUSE_TEXT_COLOR);
                draw_text(90, 205, -0.4F, game_menu_text[10], PAUSE_TEXT_COLOR);
                break;
            case PLAY_STORY:
            case PLAY_JET_GRAFFITI:
                draw_text(136, 165, -0.4F, game_menu_text[4], PAUSE_TEXT_COLOR);
                format_fullwidth(menu->remaining, number);
                sprintf(text, game_menu_text[5], number);
                draw_text(184, 205, -0.4F, text, PAUSE_TEXT_COLOR);
                break;
            }
        }
    }
    if (menu->state != PAUSE_START && menu->state != PAUSE_INTRO) {
        draw_pause_map(menu);
    }
    draw_pause_parts(menu);
#endif
    colors = *(struct Colors *)game_fade_colors;
    points = *(struct Points *)game_fade_quad;
    polygon.points = points.point;
    polygon.colors = colors.color;
    polygon.uv = 0;
    njDrawPolygon2D(&polygon, 4, -2, 32);
}

void destroy_compact_menu(PauseMenu *menu)
{
    (void)menu;
}
