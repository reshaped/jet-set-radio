#include "player/skater.h"
#include "task/demo.h"
#include "timing.h"
#include "draw/fade.h"
#include "menu/garage_challenge.h"
#include "draw/matrix.h"
#include "menu/garage_menu.h"
#include "event/letterbox.h"
#include "task/factories.h"
#include "task/scene.h"
#include "input/input.h"

static inline void close_challenge(GarageChallenge *menu, Task *bars)
{
    challenge_fade = (FadeTask *)create_fade_task(&menu->task);
    begin_fade(challenge_fade, 0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
    if (bars) {
        hide_menu_letterbox(bars, 0.5F);
    }
    menu->state = CHALLENGE_FADE_OUT;
}

void update_garage_challenge(Task *task)
{
    GarageChallenge *menu = (GarageChallenge *)task;
    Task *bars = find_task(TASK_LETTERBOX);
    Bar top, bottom;

#ifdef NONMATCHING
    if (!valid_challenge(menu->selected)) {
        set_garage_selection(GARAGE_CAROUSEL);
        return;
    }
#endif
    if (bars) {
        get_letterbox_bar(&top, LETTERBOX_TOP);
        get_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
        top.limit = bottom.limit = 86;
        top.depth = bottom.depth = -2;
        set_letterbox_bar(&top, LETTERBOX_TOP);
        set_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
    }

    switch (menu->state) {
    case CHALLENGE_START:
        if (!bars) {
            bars = ensure_menu_letterbox(task);
        }
        show_menu_letterbox(bars, 0.5F);
        menu->state = CHALLENGE_FADE_IN;
        challenge_fade = (FadeTask *)create_fade_task(task);
        begin_fade(challenge_fade, 0xff000000,
                   -(SCREEN_FADE_STEP * MOTION_STEP));
        menu->previous = menu->selected;
        menu->frame = 0;
        break;
    case CHALLENGE_FADE_IN:
        if (!get_fade_state(challenge_fade)) {
            menu->state = CHALLENGE_LISTEN;
            delete_task_reparent_child(&challenge_fade->task);
            {
                ChallengeVoices voices = challenge_voices;
                play_garage_sound(BANK_GARAGE_CHALLENGE,
                                  voices.index[menu->selected]);
            }
        }
        break;
    case CHALLENGE_LISTEN:
        if (buttons[0].pressed & PAD_A) {
            if (menu->forced) {
                close_challenge(menu, bars);
                menu->choice = CHALLENGE_ACCEPT;
            } else {
                menu->state = CHALLENGE_CONFIRM;
                menu->choice = CHALLENGE_ACCEPT;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        } else if (!menu->forced && (buttons[0].pressed & PAD_B)) {
            close_challenge(menu, bars);
            menu->cancelled = 1;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
        break;
    case CHALLENGE_CONFIRM:
        if (buttons[0].pressed & PAD_A) {
            close_challenge(menu, bars);
            if (menu->choice == CHALLENGE_ACCEPT) {
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            } else {
                menu->cancelled = 1;
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            }
        } else if (buttons[0].pressed & PAD_B) {
            menu->state = CHALLENGE_LISTEN;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else if (garage_stick_pressed(PAD_LEFT) ||
                   (buttons[0].pressed & PAD_LEFT)) {
            menu->choice = CHALLENGE_ACCEPT;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (garage_stick_pressed(PAD_RIGHT) ||
                   (buttons[0].pressed & PAD_RIGHT)) {
            menu->choice = CHALLENGE_DECLINE;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
        break;
    case CHALLENGE_FADE_OUT:
        if (!get_fade_state(challenge_fade)) {
            menu->state = CHALLENGE_LEAVE;
        }
        break;
    case CHALLENGE_LEAVE:
        if (menu->cancelled) {
            set_garage_selection(GARAGE_CAROUSEL);
        } else if (menu->forced) {
            ensure_demo_stage_loader();
            set_garage_selection(GARAGE_LEAVE);
        } else {
            Scene *scene = (Scene *)find_task(TASK_SCENE);
            GarageMenu *garage = (GarageMenu *)find_task(TASK_GARAGE);
            ChallengeStages groups = challenge_stage_groups;
            ChallengeStages indices = challenge_stage_indices;
            scene->selection.stage_group =
                groups.index[menu->selected - FIRST_CHALLENGE];
            scene->selection.stage_index =
                indices.index[menu->selected - FIRST_CHALLENGE];
            if (menu->selected == SKATER_CUBE) {
                scene->selection.character = SKATER_CUBE;
                scene->selected_skater = SKATER_BEAT;
                set_garage_selection(GARAGE_LEAVE);
            } else {
                garage->skater_select_mode = SELECT_FOR_CHALLENGE;
                set_garage_selection(GARAGE_SKATER_SELECT);
            }
        }
        break;
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}
