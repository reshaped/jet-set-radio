#include "save/settings.h"
#include "stages/stage_events.h"
#include "timing.h"
#include "event/letterbox.h"
#pragma opt_common_subs off
#include "runtime.h"
#include "motion/angles.h"
#include "system/byte.h"
#include "draw/matrix.h"
#include "input/input.h"
#include "draw/sprites.h"
#include "task/scene.h"
#include "task/stage.h"
#include "draw/fade.h"
#include "sound/playback.h"
#include "hud/trick_display.h"
#include "menu/retry_menu.h"

static FadeTask *retry_fade;
/* the last tick's stick tells a new push from a held one. nothing reads
 * retry_length */
static float retry_length;
static int retry_previous_angle;
static float retry_previous_length;

/* menu->alpha reaches 128 in about a second at either tick rate */
#ifdef JGR_PAL50
#define RETRY_ALPHA_STEP 5
#else
#define RETRY_ALPHA_STEP 4
#endif

void update_retry_menu(RetryMenu *menu)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    int stage_index = scene->selection.stage_index;
    int angle = sticks[0].angle;
    float length = sticks[0].length;

    switch (menu->state) {
    case RETRY_START:
        menu->state = RETRY_WAIT;
        break;
    case RETRY_WAIT:
        /* draw_retry_menu also adds 1 to the timer each tick, so this case
         * sees every other value. the wait lasts about a second and a half.
         * the EU and JP releases also accept GAME_TICKS_PER_SECOND - 1. this
         * case sees one of the two, so their voice always plays */
        if (++menu->timer > 3 * GAME_TICKS_PER_SECOND) {
            show_menu_letterbox(menu->bars, 0.5F);
            menu->timer = 0;
            menu->state = RETRY_FADE_IN;
#if defined(JGR_EU) || defined(JGR_JP)
        } else if (menu->timer == GAME_TICKS_PER_SECOND ||
                   menu->timer == GAME_TICKS_PER_SECOND - 1) {
#else
        } else if (menu->timer == GAME_TICKS_PER_SECOND) {
#endif
            if (!menu->mode) {
                play_effect(9, 0, 0, 6, 10, -1);
            } else if (stage_index == 8) {
                /* stage_index 8 is TOKYO_JET_TECHNIQUE. its time up plays
                 * BANK_SKATER_VOICE's sound 11 in place of 10 */
                play_effect(9, 0, 0, 6, 11, -1);
            } else {
                play_effect(9, 0, 0, 6, 10, -1);
            }
        }
        break;
    case RETRY_FADE_IN:
        menu->alpha = (menu->alpha & 255) + RETRY_ALPHA_STEP;
        if ((menu->alpha & 255) >= 128U - RETRY_ALPHA_STEP) {
            menu->alpha = 128;
            color_sprites(retry_background, 0xffffffff);
            color_sprites(retry_label, 0xffffffff);
            color_sprite(retry_background, 0,
                         ((unsigned)load_u8(&menu->alpha) << 24) | 0xffffff);
            menu->state = RETRY_CHOOSE;
            menu->timer = 0;
        }
        color_sprite(retry_background, 0,
                     ((unsigned)load_u8(&menu->alpha) << 24) | 0xffffff);
        break;
    case RETRY_CHOOSE:
        if (buttons[0].pressed & PAD_A) {
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            clear_scene_slots();
            if (menu->choice == RETRY_GARAGE) {
                request_scene(SCENE_GARAGE);
                fade_screen(0xff000000, SCREEN_FADE_STEP * MOTION_STEP);
            } else if (menu->choice == RETRY_TITLE) {
                request_scene(SCENE_TITLE_LOAD);
                fade_screen(0xff000000, SCREEN_FADE_STEP * MOTION_STEP);
            } else {
                restart_stage();
                request_scene(SCENE_STAGE);
                cover_screen();
            }
            menu->state = RETRY_FADE_OUT;
        } else if (((njSin(retry_previous_angle) >= 0.5F ||
                     retry_previous_length <= 0) &&
                    njSin(angle) < -0.5F && fabsf(njCos(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_RIGHT) ||
                   ((njSin(retry_previous_angle) <= 0.5F ||
                     retry_previous_length <= 0) &&
                    njSin(angle) > -0.5F && fabsf(njCos(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_LEFT)) {
            if (menu->selectable) {
                if (get_stage_id() == PROGRESS_INTRO) {
                    if (menu->choice == RETRY_TITLE) {
                        menu->choice = RETRY_RESTART;
                    } else {
                        menu->choice = RETRY_TITLE;
                    }
                } else {
                    menu->choice = !menu->choice;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            }
        }
        break;
    case RETRY_FADE_OUT:
        retry_fade = (FadeTask *)find_task(TASK_FADE);
        if (retry_fade && !get_fade_state(retry_fade)) {
            menu->state = RETRY_LEAVE;
        }
        break;
    case RETRY_LEAVE:
        clear_trick_points();
        delete_task(find_task(TASK_STAGE_RUN));
        break;
    }
    retry_length = sticks[0].length;
    retry_previous_angle = angle;
    retry_previous_length = length;
    menu->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(menu->task.matrix));
}
