#include "sound/music.h"
#include "timing.h"
#include "game.h"
#include "menu/garage_assets.h"
#include "draw/screen.h"
#include "textures/interface.h"
#include "draw/fade.h"
#include "task/factories.h"
#include "menu/garage_menu.h"
#include "motion/motion.h"
#include "input/input.h"
#include "menu/menu_render.h"
#include "text/text.h"

enum {
    JUKEBOX_START,
    JUKEBOX_FADE_IN,
    JUKEBOX_LISTEN,
    JUKEBOX_PREVIOUS,
    JUKEBOX_NEXT,
    JUKEBOX_FADE_OUT,
    JUKEBOX_LEAVE
};

#define MENU(task) ((MusicMenu *)(task))

void init_garage_music(Task *task)
{
    MENU(task)->state = JUKEBOX_START;
    MENU(task)->frame = 0;
    MENU(task)->track = 0;
}

void destroy_garage_music(Task *task)
{
}

void update_garage_music(Task *task)
{
    switch (MENU(task)->state) {
    case JUKEBOX_START:
        MENU(task)->state = JUKEBOX_FADE_IN;
        MENU(task)->fade = (FadeTask *)create_fade_task(task);
        begin_fade(MENU(task)->fade, 0xff000000,
                   -(SCREEN_FADE_STEP * MOTION_STEP));
        break;
    case JUKEBOX_FADE_IN:
        if (!get_fade_state(MENU(task)->fade)) {
            MENU(task)->state = JUKEBOX_NEXT;
            delete_task_reparent_child((Task *)MENU(task)->fade);
            select_jukebox_music(MENU(task)->track);
        }
        break;
    case JUKEBOX_LISTEN:
        if ((buttons[0].pressed & PAD_B) || (buttons[0].pressed & PAD_START)) {
            MENU(task)->fade = (FadeTask *)create_fade_task(task);
            begin_fade(MENU(task)->fade, 0xff000000,
                       (SCREEN_FADE_STEP * MOTION_STEP));
            MENU(task)->state = JUKEBOX_FADE_OUT;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            select_garage_music();
        } else if (garage_stick_held(PAD_LEFT) ||
                   (buttons[0].held & PAD_LEFT)) {
            MENU(task)->state = JUKEBOX_PREVIOUS;
            MENU(task)->frame = garage_music_motion->frames + (-1.0F);
            if (--MENU(task)->track < 0) {
                MENU(task)->track = JUKEBOX_TRACKS - 1;
            }
            select_jukebox_music(MENU(task)->track);
        } else if (garage_stick_held(PAD_RIGHT) ||
                   (buttons[0].held & PAD_RIGHT)) {
            MENU(task)->state = JUKEBOX_NEXT;
            if (++MENU(task)->track >= JUKEBOX_TRACKS) {
                MENU(task)->track = 0;
            }
            select_jukebox_music(MENU(task)->track);
        }
        break;
    case JUKEBOX_PREVIOUS:
        if (advance_motion(garage_music_motion, &MENU(task)->frame,
                           -MOTION_STEP, MOTION_CLAMP)) {
            MENU(task)->state = JUKEBOX_LISTEN;
            MENU(task)->frame = 0;
        }
        break;
    case JUKEBOX_NEXT:
        if (advance_motion(garage_music_motion, &MENU(task)->frame, MOTION_STEP,
                           MOTION_CLAMP)) {
            MENU(task)->state = JUKEBOX_LISTEN;
            MENU(task)->frame = 0;
        }
        break;
    case JUKEBOX_FADE_OUT:
        if (!get_fade_state(MENU(task)->fade)) {
            MENU(task)->state = JUKEBOX_LEAVE;
        }
        break;
    case JUKEBOX_LEAVE:
        set_garage_selection(GARAGE_CAROUSEL);
        break;
    }
}

void draw_garage_music(Task *task)
{
    RenderScreen screen;
    View view;
    float saved[4][4];

    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njCnkSetEasyLightColor(1, 1, 1);
    njTranslateEx(&garage_music_translation);
    njScaleEx(&garage_music_scale);
    njSetTexture(&garage_02_set_019);
    njCnkEasyDrawObject(garage_music_model);
    njSetTexture(&garage_02_set_020);
    draw_motion(garage_music_cover, garage_music_motion, MENU(task)->frame,
                MESH_EASY);
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    if (MENU(task)->state == JUKEBOX_LISTEN) {
        set_text_font(0);
#if defined(JGR_EU) || defined(JGR_JP)
        if (language == LANGUAGE_JAPANESE) {
            draw_stretched_text(130, 135, -40,
                                garage_track_titles[MENU(task)->track], 0.66F,
                                1);
            draw_stretched_text(130, 165, -40,
                                garage_track_artists[MENU(task)->track], 0.66F,
                                1);
            return;
        }
#endif
        draw_plain_text(130, 135, -40, garage_track_titles[MENU(task)->track]);
        draw_plain_text(130, 165, -40, garage_track_artists[MENU(task)->track]);
    }
}
