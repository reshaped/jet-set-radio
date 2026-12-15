#include "garage_menu.h"
#include "timing.h"
#include "draw/rectangle.h"
#include "save/models.h"
#include "save/scene.h"
#include "textures/interface.h"
#include "draw/ninja_state.h"
#include "game.h"
#include "draw/chunk_light.h"
#include "input/input.h"
#include "draw/matrix.h"
#include "menu/menu_render.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "sound/playback.h"
#include "menu/garage_menu.h"
#include "motion/motion.h"
#include "draw/sprites.h"
#include "text/text.h"

enum { PASSPORT_SAVE_FIRST, PASSPORT_OPEN_NOW };

enum {
    PASSPORT_START,
    PASSPORT_FADE_IN,
    PASSPORT_UNAVAILABLE,
    PASSPORT_INTRO,
    PASSPORT_CHOOSE,
    PASSPORT_WAIT_SAVE,
    PASSPORT_FADE_OUT,
    PASSPORT_LEAVE
};

void open_passport(Task *);

void init_passport_menu(Task *task)
{
    PassportMenu *menu = (PassportMenu *)task;
    menu->state = PASSPORT_START;
    menu->selection = PASSPORT_SAVE_FIRST;
    menu->frame = 0;
    menu->left_frame = 0;
    menu->right_frame = 0;
    menu->end_frame = 0;
    menu->show_text = 0;
    menu->cancelled = 0;
    menu->dialog = 0;
    if (passport_available()) {
        menu->show_options = 1;
        menu->unavailable = 0;
    } else {
        menu->show_options = 0;
        menu->unavailable = 1;
    }
}

#define FADE(step)                                                             \
    if (!fade)                                                                 \
        fade = (FadeTask *)create_fade_task(task);                             \
    begin_fade(fade, 0xff000000, step)

void update_passport_menu(Task *task)
{
    PassportMenu *menu = (PassportMenu *)task;
    FadeTask *fade = (FadeTask *)find_task(TASK_FADE);
    switch (menu->state) {
    case PASSPORT_START:
        FADE(-(SCREEN_FADE_STEP * MOTION_STEP));
        menu->state = PASSPORT_FADE_IN;
        break;
    case PASSPORT_FADE_IN:
        if (!get_fade_state(fade)) {
            if (menu->unavailable) {
                menu->state = PASSPORT_UNAVAILABLE;
            } else {
                menu->state = PASSPORT_INTRO;
            }
            delete_task_reparent_child(&fade->task);
        }
        break;
    case PASSPORT_UNAVAILABLE:
        if ((buttons[0].pressed & PAD_A) || (buttons[0].pressed & PAD_B) ||
            (buttons[0].pressed & PAD_START)) {
            FADE(SCREEN_FADE_STEP * MOTION_STEP);
            menu->state = PASSPORT_FADE_OUT;
            menu->cancelled = 1;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
        break;
    case PASSPORT_INTRO:
        if (menu->frame >= menu->end_frame) {
            menu->state = PASSPORT_CHOOSE;
            menu->left_frame = 0;
            menu->right_frame = 0;
            menu->show_text = 1;
        }
        break;
    case PASSPORT_CHOOSE:
        if (garage_stick_pressed(PAD_LEFT) || (buttons[0].pressed & PAD_LEFT)) {
            menu->selection = PASSPORT_SAVE_FIRST;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (garage_stick_pressed(PAD_RIGHT) ||
                   (buttons[0].pressed & PAD_RIGHT)) {
            menu->selection = PASSPORT_OPEN_NOW;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
        if (buttons[0].pressed & PAD_A) {
            switch (menu->selection) {
            case PASSPORT_SAVE_FIRST:
                menu->dialog = create_save_dialog(task, MODE_SAVE);
                menu->show_options = 0;
                menu->state = PASSPORT_WAIT_SAVE;
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                return;
            case PASSPORT_OPEN_NOW:
                open_passport(task);
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                FADE((SCREEN_FADE_STEP * MOTION_STEP));
                menu->state = PASSPORT_FADE_OUT;
                return;
            }
        }
        if ((buttons[0].pressed & PAD_B) || (buttons[0].pressed & PAD_START)) {
            FADE(SCREEN_FADE_STEP * MOTION_STEP);
            menu->state = PASSPORT_FADE_OUT;
            menu->cancelled = 1;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
        break;
    case PASSPORT_WAIT_SAVE:
        if (menu->dialog && !find_task(TASK_SAVE_DIALOG)) {
            menu->dialog = 0;
#ifdef JGR_JP
            if (!save_skipped) {
                open_passport(task);
            } else {
                menu->cancelled = 1;
            }
#else
            open_passport(task);
#endif
            FADE((SCREEN_FADE_STEP * MOTION_STEP));
            menu->state = PASSPORT_FADE_OUT;
        }
        break;
    case PASSPORT_FADE_OUT:
        if (!get_fade_state(fade)) {
            menu->state = PASSPORT_LEAVE;
        }
        break;
    case PASSPORT_LEAVE:
        if (menu->cancelled) {
            set_garage_selection(GARAGE_CAROUSEL);
        }
        break;
    }
}

#pragma opt_common_subs off

void draw_passport_options(PassportMenu *);
void draw_passport_notice(PassportMenu *);

typedef struct {
    Model *back, *left, *right;
    Motion *open, *left_open, *right_open, *left_loop, *right_loop;
} PassportModels;

/* the garage archive's data loads at demo_buffer, 0x8c800000. MODELS
 * addresses a PassportModels in it, STRINGS is map_text, and NOTICE reads a
 * sprite list's pointer */
#define MODELS ((PassportModels *)0x8c8001a0)
#define STRINGS (*(const char ***)0x8c80034c)
#define NOTICE (*(SpriteList **)0x8c8004e8)

void draw_passport_menu(Task *task)
{
    PassportMenu *menu = (PassportMenu *)task;
    if (menu->show_options) {
        draw_passport_options(menu);
    } else if (menu->unavailable) {
        draw_passport_notice(menu);
    }
}

void draw_passport_options(PassportMenu *menu)
{
    Camera camera;
    Vec3 direction, light;
    Model *back;
    Model *left;
    Motion *open;
    Motion *left_motion;
    Model *right;
    Motion *right_motion;
    int clamp;

    back = MODELS->back;
    open = MODELS->open;
    menu->end_frame = open->frames - 1;
    left = MODELS->left;
    right = MODELS->right;
    if (menu->state <= PASSPORT_INTRO) {
        left_motion = MODELS->left_open;
        right_motion = MODELS->right_open;
        clamp = 1;
    } else {
        left_motion = MODELS->left_loop;
        right_motion = MODELS->right_loop;
        clamp = 0;
    }
    njPushMatrixEx();
    njUnitMatrix(0);
    njInitCamera(&camera);
    njSetCamera(&camera);
    direction.x = 0;
    direction.y = 0;
    direction.z = -1;
    njCalcVector(0, &direction, &light);
    set_chunk_light_direction(light.x, light.y, light.z);
    set_chunk_light_intensity(1, 0.5F);
    set_chunk_light_colors(0xffffffff, 0xff808080);
    {
        float x = -1.5F, y = 2.5F, z = -51.0F;
        njTranslate(0, x, y, z);
    }

    draw_motion(back, open, menu->frame, MESH_TOON);
    advance_motion(open, &menu->frame, MOTION_STEP, MOTION_CLAMP);
    draw_motion(left, left_motion, menu->left_frame, MESH_TOON);
    draw_motion(right, right_motion, menu->right_frame, MESH_TOON);
    if (!menu->selection) {
        advance_motion(left_motion, &menu->left_frame, MOTION_STEP, clamp);
        if (menu->state <= PASSPORT_INTRO) {
            advance_motion(right_motion, &menu->right_frame, MOTION_STEP,
                           clamp);
        }
    } else {
        advance_motion(right_motion, &menu->right_frame, MOTION_STEP, clamp);
    }
    if (menu->show_text) {
        const char *text;
        int x, width;
        set_text_font(0);
        text = STRINGS[42];
        width = plain_full_width(text);
        x = 320;
        draw_text(x - width / 2, 196, -2.0F, text, 0xfff0f0f0);
        text = STRINGS[43];
        draw_text(320 - plain_full_width(text) / 2, 228, -2.0F, text,
                  0xfff0f0f0);
        text = STRINGS[44];
        draw_text(320 - plain_full_width(text) / 2, 260, -2.0F, text,
                  0xfff0f0f0);

        njPushMatrixEx();
        {
            float x = -0.8F, y = -42.0F;
            njTranslate(0, x, y, 0.2F);
        }
        draw_toon_object(menu_left);
        draw_toon_object(menu_right);
        njPopMatrixEx();
    }
    njPopMatrixEx();
}

void draw_passport_notice(PassportMenu *menu)
{
#if defined(JGR_EU) || defined(JGR_JP)
    if (language == LANGUAGE_JAPANESE) {
        const char *text;
        int x, width;

        draw_rectangle(0, 0, 640, 480, -5.0F, 0xff000000, NJD_FILL);
        set_text_font(1);
        text = STRINGS[46];
        width = plain_full_width(text);
        x = 320;
        draw_text(x - width / 2, 64, -2.0F, text, 0xfff0f0f0);
        text = STRINGS[47];
        draw_text(320 - plain_full_width(text) / 2, 112, -2.0F, text,
                  0xfff0f0f0);
        text = STRINGS[48];
        draw_text(320 - plain_full_width(text) / 2, 160, -2.0F, text,
                  0xfff0f0f0);
        text = STRINGS[49];
        draw_text(320 - plain_full_width(text) / 2, 272, -2.0F, text,
                  0xfff0f0f0);
        text = STRINGS[50];
        draw_text(320 - plain_full_width(text) / 2, 320, -2.0F, text,
                  0xfff0f0f0);
        text = STRINGS[51];
        draw_scaled_color_text(320 - full_text_width(text, 0.75F) / 2, 416,
                               -2.0F, text, 0xfff0f0f0, 0.75F);
        return;
    }
#endif
    position_sprites(NOTICE, 0, 0, -2.0F);
    draw_sprites(&garage_00_set_000, NOTICE);
}

void destroy_passport_menu(Task *task)
{
}

void open_passport(Task *task)
{
    request_passport();
}
