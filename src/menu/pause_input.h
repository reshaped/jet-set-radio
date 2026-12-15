/* this header defines update_pause_menu, or update_tutorial_menu where
 * TUTORIAL_PAUSE is defined. pause_menu.c and pause_tutorial.c each include
 * it, with its own statics */
#include "stages/stage_events.h"
#include "sound/music.h"
#include "object/stage_play.h"
#include "menu/pause_menu.h"
#include "player/player_input.h"
#include "runtime.h"
#include "motion/angles.h"
#include "hud/trick_display.h"
#include "task/factories.h"
#include "draw/grid_fade.h"
#include "vmu/lcd.h"
#include "sound/playback.h"
#include "sound/sound.h"
#include "task/queue.h"
#include "save/settings.h"
#include "input/input.h"
#ifndef TUTORIAL_PAUSE
#include "player/player.h"
#include "stages/stage_targets.h"
#endif

/* pause_previous_angle and pause_previous_length keep the last tick's
 * stick, which tells a new push from a held one. nothing reads pause_length */
static GridFade *pause_exit;
static float pause_length;
static int pause_previous_angle;
static float pause_previous_length;

/* @bug a stick pushed straight right doesn't move the balance. it reports
 * STICK_NEUTRAL_ANGLE, as a centered stick does. the original rejects that
 * angle's sine of 1, and the port tests the stick's length instead */
#ifdef NONMATCHING
#define RIGHT_HELD(angle)                                                      \
    ((buttons[0].held & PAD_RIGHT) ||                                          \
     (sticks[0].length > 0 && njSin(angle) > 0.5F &&                           \
      fabsf(njCos(angle)) < 0.5F))
#define LEFT_HELD(angle)                                                       \
    ((buttons[0].held & PAD_LEFT) ||                                           \
     (sticks[0].length > 0 && njSin(angle) < -0.5F &&                          \
      fabsf(njCos(angle)) < 0.5F))
#else
#define RIGHT_HELD(angle)                                                      \
    ((njSin(angle) < 1 && njSin(angle) > 0.5F &&                               \
      fabsf(njCos(angle)) < 0.5F) ||                                           \
     (buttons[0].held & PAD_RIGHT))
#define LEFT_HELD(angle)                                                       \
    ((njSin(angle) < -0.5F && fabsf(njCos(angle)) < 0.5F) ||                   \
     (buttons[0].held & PAD_LEFT))
#endif

/* a held stick or pad moves the balance by BALANCE_STEP a tick, until it
 * reaches 0 or 1. set_sound_preset takes it as a preset from 0 to
 * BALANCE_PRESETS */
#define BALANCE_STEP 0.01F
#define BALANCE_PRESETS 16.0F

static inline void adjust_balance(int angle)
{
    if (RIGHT_HELD(angle) && game_settings.sound_balance < 1) {
        game_settings.sound_balance += BALANCE_STEP;
    } else if (LEFT_HELD(angle) && game_settings.sound_balance > 0) {
        game_settings.sound_balance -= BALANCE_STEP;
    }
#ifdef NONMATCHING
    if (game_settings.sound_balance > 1.0F) {
        game_settings.sound_balance = 1.0F;
    } else if (game_settings.sound_balance < 0.0F) {
        game_settings.sound_balance = 0.0F;
    }
#endif
    set_sound_preset((int)(game_settings.sound_balance * BALANCE_PRESETS));
}

#ifdef TUTORIAL_PAUSE
void update_tutorial_menu(PauseMenu *menu)
#else
void update_pause_menu(PauseMenu *menu)
#endif
{
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    PlayTask *parent;
    PlayerInput *input;
#ifndef TUTORIAL_PAUSE
    Task *targets;
    Player *player;
    int *goal;
#endif

#ifndef TUTORIAL_PAUSE
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(10, 5);
    njCnkSetEasyLightColor(1, 1, 1);
#endif
    menu->angle += 0x71c;
    ++menu->frame;
    switch (menu->state) {
    case PAUSE_START:
        menu->frame = 0;
        menu->state = PAUSE_INTRO;
        break;
    case PAUSE_INTRO:
        if (menu->frame >= PAUSE_CYCLE) {
#ifndef TUTORIAL_PAUSE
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
#endif
            menu->state = PAUSE_CHOOSE;
        }
        break;
    case PAUSE_CHOOSE:
        parent = (PlayTask *)find_task(TASK_PLAY);
#ifdef NONMATCHING
        if (!parent) {
            request_enable = 1;
            delete_task(&menu->task);
            lower_master_volume(0);
            break;
        }
#endif
        if (buttons[0].pressed & PAD_START) {
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            request_enable = 1;
            delete_task(&menu->task);
            lower_master_volume(0);
            parent->step = PLAY_RUNNING;
        } else if (buttons[0].pressed & PAD_A) {
            if (menu->choice == PAUSE_RESUME) {
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
                input = (PlayerInput *)find_task(TASK_PLAYER_INPUT);
                if (input) {
                    /* A held in both samples is no new press. the skater
                     * ignores the A that resumed */
                    input->current.buttons =
                        (input->current.buttons & 255) | PLAYER_BUTTON_A;
                    input->previous = (input->previous & 255) | PLAYER_BUTTON_A;
                }
                request_enable = 1;
                delete_task(&menu->task);
#ifndef NONMATCHING
                parent = (PlayTask *)find_task(TASK_PLAY);
#endif
                parent->step = PLAY_RUNNING;
            } else if (menu->choice == PAUSE_QUIT) {
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                pause_exit = (GridFade *)create_grid_fade(&menu->task);
                reset_pause_quit_sound();
                start_grid_fade(pause_exit, 1);
#ifdef TUTORIAL_PAUSE
                request_scene(SCENE_TITLE);
#elif defined(JGR_JP)
                if (buttons[0].held & PAD_R) {
                    Task *marker = find_task(TASK_ROUTE_MARKER);
                    if (marker) {
                        delete_task(marker);
                    }
                    restart_stage();
                    request_enable = 1;
                    request_scene(SCENE_STAGE);
                } else {
                    request_scene(SCENE_GARAGE);
                }
#else
                request_scene(SCENE_GARAGE);
#endif
                menu->state = PAUSE_FADE_OUT;
                set_lcd_mode(LCD_DEFAULT);
            }
        } else if (((njSin(pause_previous_angle) >= 0.5F ||
                     pause_previous_length <= 0) &&
                    njSin(angle) < -0.5F && fabsf(njCos(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_RIGHT) ||
                   ((njSin(pause_previous_angle) <= 0.5F ||
                     pause_previous_length <= 0) &&
                    njSin(angle) > -0.5F && fabsf(njCos(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_LEFT)) {
            if (menu->choice == PAUSE_BALANCE) {
                adjust_balance(angle);
            } else if (get_stage_id()) {
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
                if (menu->choice == PAUSE_QUIT) {
                    menu->choice = PAUSE_RESUME;
                } else {
                    menu->choice = PAUSE_QUIT;
                }
            }
#ifdef TUTORIAL_PAUSE
        } else if (LEFT_HELD(angle) || RIGHT_HELD(angle)) {
            if (menu->choice == PAUSE_BALANCE) {
                adjust_balance(angle);
            }
#else
        } else if ((LEFT_HELD(angle) || RIGHT_HELD(angle)) &&
                   menu->choice == PAUSE_BALANCE) {
            adjust_balance(angle);
        } else if (((njCos(pause_previous_angle) <= -0.5F ||
                     pause_previous_length <= 0) &&
                    njCos(angle) > 0.5F && fabsf(njSin(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_UP) ||
                   ((njCos(pause_previous_angle) >= 0.5F ||
                     pause_previous_length <= 0) &&
                    njCos(angle) < -0.5F && fabsf(njSin(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_DOWN)) {
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            if (menu->choice == PAUSE_BALANCE) {
                menu->choice = PAUSE_RESUME;
            } else {
                menu->choice = PAUSE_BALANCE;
            }
#endif
        }
        break;
    case PAUSE_FADE_OUT:
        if (!grid_fade_state(pause_exit)) {
            menu->state = PAUSE_LEAVE;
        }
        break;
    case PAUSE_LEAVE:
        clear_trick_points();
        request_enable = 1;
#ifdef TUTORIAL_PAUSE
        delete_task(find_task(TASK_STAGE_RUN));
        delete_task(find_task(TASK_PLAY));
        request_scene(SCENE_TITLE_LOAD);
#else
        delete_task(find_task(TASK_PLAY));
        delete_task(find_task(TASK_STAGE_RUN));
#endif
        break;
    }
    pause_length = sticks[0].length;
    pause_previous_angle = angle;
    pause_previous_length = length;
}
