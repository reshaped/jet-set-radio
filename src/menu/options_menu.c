#include "archives/buffers.h"
#include "sound/music.h"
#include "timing.h"
#include "vmu/vibration.h"
#include "draw/screen.h"
#include "runtime.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "task/factories.h"
#include "menu/menu_render.h"
#include "sound/playback.h"
#include "sound/sound.h"
#include "save/settings.h"
#include "save/models.h"
#include "input/input.h"
#include "textures/lists.h"

enum { OPTION_START, OPTION_INTRO, OPTION_CHOOSE, OPTION_LEAVE };

enum { OPTION_SOUND, OPTION_VIBRATION, OPTION_COUNT };

typedef struct {
    Task task;
    int state, selection;
    signed char sound_mode, vibration_disabled;
    Vec3 position;
    float scale, frame;
    int reserved;
} OptionsTask;

/* the last tick's stick tells a new push from a held one */
float options_previous_length;
int options_previous_angle;

/* BANK_SYSTEM's sound as the options menu opens */
#define OPTIONS_OPEN_SOUND 10
/* vibration.c's pattern 22, a strong pulse of 5 ticks, as vibration turns on */
#define VIBRATION_ON_PATTERN 22

int pdVibMxIsReady(int port);
void njCnkDrawObject(Model *model);

void update_options_menu(OptionsTask *menu);
void draw_options_menu(OptionsTask *menu);
void init_options_menu(OptionsTask *menu);
void destroy_options_menu(OptionsTask *menu);

Task *create_options_menu(Task *parent, int mode)
{
    return create_task(parent, (TaskCallback)update_options_menu,
                       (TaskCallback)draw_options_menu,
                       (TaskCallback)init_options_menu,
                       (TaskCallback)destroy_options_menu, sizeof(OptionsTask),
                       TASK_OPTIONS, 0);
}

void init_options_menu(OptionsTask *menu)
{
    menu->state = OPTION_START;
    menu->selection = OPTION_SOUND;
    menu->sound_mode = game_settings.sound_mode;
    menu->vibration_disabled = game_settings.vibration_disabled;
    menu->scale = 1.0F;
    menu->position.x = 0.0F;
    menu->position.y = 0.0F;
    menu->position.z = -44.0F;
    menu->frame = 0.0F;
    menu->reserved = 0;
    stop_options_music();
}

/* set_sound_mode writes game_settings.sound_mode itself, so both choices
 * reach game_settings as they change */
static inline void toggle_option(OptionsTask *menu)
{
    switch (menu->selection) {
    case OPTION_SOUND:
        if (menu->sound_mode == SOUND_STEREO) {
            menu->sound_mode = SOUND_MONO;
            set_sound_mode(SOUND_MONO);
        } else {
            menu->sound_mode = SOUND_STEREO;
            set_sound_mode(SOUND_STEREO);
        }
        break;
    case OPTION_VIBRATION:
        if (menu->vibration_disabled == 0) {
            menu->vibration_disabled = 1;
            game_settings.vibration_disabled = menu->vibration_disabled;
        } else {
            menu->vibration_disabled = 0;
            game_settings.vibration_disabled = menu->vibration_disabled;
            start_vibration(VIBRATION_ON_PATTERN, 1.0F);
        }
        break;
    }
}

void update_options_menu(OptionsTask *menu)
{
    int angle = sticks[0].angle;
    float length = sticks[0].length;

#ifdef JGR_SETTINGS_TEXTURE
    read_settings_texture();
#endif
    switch (menu->state) {
    case OPTION_START:
        PLAY_MENU_SOUND(OPTIONS_OPEN_SOUND);
        menu->state = OPTION_INTRO;
        break;
    case OPTION_INTRO:
        /* draw_options_menu moves to OPTION_CHOOSE once the intro ends */
        break;
    case OPTION_CHOOSE:
        if (buttons[0].pressed & PAD_A) {
            break;
        }
        if (buttons[0].pressed & PAD_B) {
            menu->state = OPTION_LEAVE;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            break;
        }
        if ((!(njSin(options_previous_angle) < 0.5F &&
               options_previous_length > 0.0F) &&
             njSin(angle) < -0.5F && fabsf(njCos(angle)) < 0.5F &&
             length > 0.0F) ||
            (buttons[0].pressed & PAD_RIGHT)) {
            toggle_option(menu);
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            break;
        }
        if ((!(njSin(options_previous_angle) > 0.5F &&
               options_previous_length > 0.0F) &&
             njSin(angle) > -0.5F && fabsf(njCos(angle)) < 0.5F &&
             length > 0.0F) ||
            (buttons[0].pressed & PAD_LEFT)) {
            toggle_option(menu);
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            break;
        }
        if (pdVibMxIsReady(VIBRATION_PORT)) {
            if ((!(njCos(options_previous_angle) > -0.5F &&
                   options_previous_length > 0.0F) &&
                 njCos(angle) > 0.5F && fabsf(njSin(angle)) < 0.5F &&
                 length > 0.0F) ||
                (buttons[0].pressed & PAD_UP)) {
                if (--menu->selection < OPTION_SOUND) {
                    menu->selection = OPTION_VIBRATION;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
                break;
            }
            if ((!(njCos(options_previous_angle) < 0.5F &&
                   options_previous_length > 0.0F) &&
                 njCos(angle) < -0.5F && fabsf(njSin(angle)) < 0.5F &&
                 length > 0.0F) ||
                (buttons[0].pressed & PAD_DOWN)) {
                if (++menu->selection == OPTION_COUNT) {
                    menu->selection = OPTION_SOUND;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
                break;
            }
        } else {
            menu->selection = OPTION_SOUND;
        }
        break;
    case OPTION_LEAVE:
        delete_task(&menu->task);
        break;
    }
#ifdef JGR_SETTINGS_TEXTURE
    write_settings_texture();
#endif
    options_previous_angle = angle;
    options_previous_length = length;
    menu->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(menu->task.matrix));
}

#pragma opt_common_subs off
void draw_options_menu(OptionsTask *menu)
{
    RenderScreen screen;
    View view;
    float matrix[4][4];

    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1.0F, 1.0F, 1.0F);
    njCnkSetEasyLightIntensity(1.0F, 0.5F);
    njCnkSetEasyLightColor(1.0F, 1.0F, 1.0F);
    njPushMatrix(0);
    translate(menu->position.x, menu->position.y, menu->position.z);
    scale_matrix(menu->scale, menu->scale, menu->scale);
    if (!find_task(TASK_SAVE_MENU)) {
        njCnkDrawObject(*(Model **)option_buffer);
    }

    switch (menu->state) {
    case OPTION_START:
        break;
    case OPTION_INTRO:
        translate(0, 0, 2);
        if (animate_once(choice_intro, choice_intro_motions, menu->frame) ==
            1) {
            menu->state = OPTION_CHOOSE;
        }
        animate_once(choice_intro_a, choice_intro_motion_a, menu->frame);
        animate_once(choice_intro_c, choice_intro_motion_c, menu->frame);
        if (pdVibMxIsReady(VIBRATION_PORT)) {
            animate_once(choice_intro_b, choice_intro_motion_b, menu->frame);
            animate_once(choice_intro_d, choice_intro_motion_d, menu->frame);
        }
        break;
    case OPTION_CHOOSE:
        if (find_task(TASK_SAVE_MENU)) {
            animate_loop(choice_frame, choice_frame_motions, menu->frame);
        }
        translate(0, 0, 2);
        animate_selection(choice_headings, choice_heading_motions, menu->frame,
                          menu->selection);
        if (menu->sound_mode == SOUND_STEREO) {
            if (menu->selection == OPTION_SOUND) {
                animate_loop(choice_ca, choice_ca_motions, menu->frame);
            } else {
                animate_loop(choice_ca, choice_ca_motions, 0.0F);
            }
        } else {
            if (menu->selection == OPTION_SOUND) {
                animate_loop(choice_ac, choice_ac_motions, menu->frame);
            } else {
                animate_loop(choice_ac, choice_ac_motions, 0.0F);
            }
        }
        if (pdVibMxIsReady(VIBRATION_PORT)) {
            if (menu->vibration_disabled == 0) {
                if (menu->selection == OPTION_VIBRATION) {
                    animate_loop(choice_db, choice_db_motions, menu->frame);
                } else {
                    animate_loop(choice_db, choice_db_motions, 0.0F);
                }
            } else {
                if (menu->selection == OPTION_VIBRATION) {
                    animate_loop(choice_bd, choice_bd_motions, menu->frame);
                } else {
                    animate_loop(choice_bd, choice_bd_motions, 0.0F);
                }
            }
        }
        break;
    }
    menu->frame += MOTION_STEP;
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
}

#pragma opt_common_subs reset
void destroy_options_menu(OptionsTask *menu)
{
#ifndef JGR_SETTINGS_TEXTURE
    game_settings.sound_mode = menu->sound_mode;
    game_settings.vibration_disabled = menu->vibration_disabled;
#endif
}
