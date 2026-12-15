#include "player/skater.h"
#include "task/demo.h"
#include "timing.h"
#include "object/scene_load.h"
#include "menu/character_select_draw.h"
#include "event/letterbox.h"
#include "menu/garage_menu.h"
#include "task/scene.h"
#include "draw/fade.h"
#include "input/input.h"

/* copy propagation is off for the whole file */
#pragma opt_propagation off

/* whether a decrement took index below the first slot. a long holds the -1
 * it is compared with, for the original's bytes */
static inline int below_first(int index)
{
    long invalid = -1;
    return index == invalid;
}

static inline void accept_skater(CharacterSelect *menu, Task *bars)
{
    if (!menu->confirmed) {
        ensure_demo_stage_loader();
        menu->confirmed = 1;
    }
    if (bars) {
        hide_menu_letterbox(bars, 0.5F);
    }
    if (*garage_camera_tracks[skater_by_slot[menu->selected_slot]]) {
        menu->pose_ticks = 0;
        menu->state = SKATER_SELECT_POSE;
        menu->select_motion_state = SKATER_POSE_START;
        garage_frames[skater_by_slot[menu->selected_slot]] = 0.0F;
    } else {
        if (!find_task(TASK_FADE)) {
            ensure_fade(&menu->task);
        }
        fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
        menu->state = SKATER_SELECT_FADE_OUT;
    }
    PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
}

#define AUTO_SELECT (menu->player_slot == 1 && menu->mode == SELECT_WITH_RIVAL)
#define CURRENT_SKATER skater_by_slot[menu->selected_slot]

void update_character_select(Task *task)
{
    CharacterSelect *menu = (CharacterSelect *)task;
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    Task *bars = find_task(TASK_LETTERBOX);
    CharacterVoiceIds voices = character_voice_ids;
    Bar top, bottom;
    Task *fade;
    GarageMenu *garage;

    if (bars) {
        get_letterbox_bar(&top, LETTERBOX_TOP);
        get_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
        top.limit = bottom.limit = 86.0F;
        top.depth = bottom.depth = -0.99F;
        set_letterbox_bar(&top, LETTERBOX_TOP);
        set_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
    }

    switch (menu->state) {
    case SKATER_SELECT_START:
        fade = find_task(TASK_FADE);
        prepare_skater_list(menu);
        if (!bars) {
            bars = ensure_menu_letterbox(task);
        }
        show_menu_letterbox(bars, 0.5F);
        if (!fade) {
            ensure_fade(task);
        }
        fade_screen(0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
        menu->state = SKATER_SELECT_FADE_IN;
        menu->previous_slot = menu->selected_slot;
        menu->camera_eye_frame = 0.0F;
        menu->camera_target_frame = 0.0F;
        menu->select_motion_state = SKATER_POSE_IDLE;
        break;
    case SKATER_SELECT_FADE_IN:
        if (!fade_active()) {
            menu->state = SKATER_SELECT_BROWSE;
        }
        break;
    case SKATER_SELECT_BROWSE:
        if ((AUTO_SELECT && scene->selected_skater == CURRENT_SKATER) ||
            (!AUTO_SELECT && (buttons[0].pressed & PAD_A))) {
            accept_skater(menu, bars);
        } else if (!AUTO_SELECT && (buttons[0].pressed & PAD_B)) {
            fade = find_task(TASK_FADE);
            garage = (GarageMenu *)find_task(TASK_GARAGE);
            garage->return_mode = GARAGE_RETURN_SKATER;
            if (!fade) {
                ensure_fade(task);
            }
            fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = SKATER_SELECT_FADE_OUT;
            menu->previous_slot = menu->selected_slot;
            menu->selected_slot = SKATER_SLOT_CANCELLED;
            delete_scene_loader();
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else if (!AUTO_SELECT && (garage_stick_held(PAD_LEFT) ||
                                    (buttons[0].held & PAD_LEFT))) {
            menu->previous_slot = menu->selected_slot;
            do {
                if (below_first(--menu->selected_slot)) {
                    menu->selected_slot = GARAGE_SKATERS - 1;
                }
            } while (skater_available[CURRENT_SKATER] < 0);
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = SKATER_SELECT_PAN;
            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE, 0, -1);
        } else if ((AUTO_SELECT && scene->selected_skater != CURRENT_SKATER) ||
                   (!AUTO_SELECT && (garage_stick_held(PAD_RIGHT) ||
                                     (buttons[0].held & PAD_RIGHT)))) {
            menu->previous_slot = menu->selected_slot;
            do {
                if (++menu->selected_slot == GARAGE_SKATERS) {
                    menu->selected_slot = 0;
                }
            } while (skater_available[CURRENT_SKATER] < 0);
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = SKATER_SELECT_PAN;
            play_effect(EFFECT_DIRECT_SHOT, 0, 0, BANK_GARAGE, 0, -1);
        }
        break;
    case SKATER_SELECT_PAN:
        if (!AUTO_SELECT && (buttons[0].pressed & PAD_A)) {
            accept_skater(menu, bars);
            menu->previous_slot = menu->selected_slot;
            break;
        }
        if (menu->camera_target_frame < PAN_TARGET_FRAMES &&
            menu->camera_eye_frame < PAN_TARGET_FRAMES) {
            if (buttons[0].held & PAD_R) {
                menu->camera_target_frame += 3.0F * (float)MOTION_STEP;
            } else {
                menu->camera_target_frame += MOTION_STEP;
            }
            if (menu->camera_target_frame > PAN_TARGET_FRAMES) {
                menu->camera_target_frame = PAN_TARGET_FRAMES;
            }
        }
        if (menu->camera_eye_frame < PAN_EYE_FRAMES) {
            if (buttons[0].held & PAD_R) {
                menu->camera_eye_frame += 3.0F * (float)MOTION_STEP;
            } else {
                menu->camera_eye_frame += MOTION_STEP;
            }
            if (menu->camera_eye_frame > PAN_EYE_FRAMES) {
                menu->camera_eye_frame = PAN_EYE_FRAMES;
            }
        } else {
            menu->state = SKATER_SELECT_BROWSE;
            menu->previous_slot = menu->selected_slot;
            menu->camera_eye_frame = 0.0F;
            menu->camera_target_frame = 0.0F;
        }
        if (menu->camera_eye_frame >= PAN_HALFWAY && bars) {
            show_menu_letterbox(bars, 0.5F);
        }
        break;
    case SKATER_SELECT_POSE:
        if (menu->select_motion_state == SKATER_POSE_DONE ||
            (buttons[0].pressed & PAD_A)) {
            if (!find_task(TASK_FADE)) {
                ensure_fade(task);
            }
            fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
            menu->state = SKATER_SELECT_FADE_OUT;
        }
        if (menu->pose_ticks == character_voice_ticks[CURRENT_SKATER]) {
            play_garage_sound(BANK_GARAGE_SKATER, voices.id[CURRENT_SKATER]);
            ++menu->pose_ticks;
        } else {
            ++menu->pose_ticks;
        }
        break;
    case SKATER_SELECT_FADE_OUT:
        if (!fade_active()) {
            menu->state = SKATER_SELECT_FINISH;
        }
        break;
    case SKATER_SELECT_FINISH:
        if (bars) {
            delete_task(bars);
        }
        if (menu->selected_slot == SKATER_SLOT_CANCELLED) {
            if (menu->mode == SELECT_FOR_CHALLENGE) {
                set_garage_selection(GARAGE_CHALLENGE);
            } else if (menu->player_slot) {
                --menu->player_slot;
                menu->state = SKATER_SELECT_START;
            } else {
                set_garage_selection(GARAGE_STAGE_MAP);
            }
        } else {
            find_task(TASK_GARAGE);
            if (!menu->player_slot) {
                scene->selection.character = CURRENT_SKATER;
#ifdef JGR_JP
                if (scene->selection.character == SKATER_POISON_JAM &&
                    (buttons[0].held & PAD_X)) {
                    scene->selection.character = SKATER_POISON_JAM_ALT;
                }
#endif
            } else {
                scene->selected_skater = CURRENT_SKATER;
            }
            if (menu->mode != SELECT_FOR_CHALLENGE &&
                menu->player_slot < menu->mode) {
                ++menu->player_slot;
                menu->state = SKATER_SELECT_START;
            } else {
                set_garage_selection(GARAGE_LEAVE);
            }
        }
        break;
    }
}

void draw_character_select(Task *task)
{
    CharacterSelect *menu = (CharacterSelect *)task;
    if (!menu->select_motion_state) {
        draw_skater_menu(menu);
    } else {
        draw_skater_animation(menu);
    }
}
