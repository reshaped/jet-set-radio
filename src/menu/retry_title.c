#include "menu/retry_menu.h"
#include "draw/screen.h"
#include "menu/menu_render.h"
#include "draw/game_resources.h"
#include "task/stage.h"

void draw_retry_title(int frame, int mode)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    KeyMotion *motion = GAME_KEY_MOTION(0x0b4);
    Model *model = GAME_MODEL(0x078);

    init_game_screen(&screen, 500, 320, 240);
    if (mode == RETRY_TIME_UP) {
        unsigned state = get_play_state();
        switch (state) {
        case PLAY_STORY:
        case PLAY_JET_GRAFFITI:
        case PLAY_GANG_CHASE:
        case PLAY_TRICK_TRIAL:
            model = GAME_MODEL(0x098);
            motion = GAME_KEY_MOTION(0x0d4);
            break;
        case PLAY_RACE:
        case PLAY_UNUSED_7:
        case PLAY_JET_CRUSH:
            model = GAME_MODEL(0x084);
            motion = GAME_KEY_MOTION(0x0ac);
            break;
        case PLAY_JET_TECHNIQUE:
            model = GAME_MODEL(0x094);
            motion = GAME_KEY_MOTION(0x0d8);
            break;
        }
    } else {
        switch (get_play_state()) {
        case PLAY_RACE:
        case PLAY_UNUSED_7:
        case PLAY_JET_CRUSH:
            model = GAME_MODEL(0x084);
            motion = GAME_KEY_MOTION(0x0ac);
            break;
        }
    }
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(50, 25);
    njCnkSetEasyLightColor(1, 1, 1);
    if (frame < motion->frames) {
        njTranslate(0, 0, 0, -1.1F);
        njScale(0, 0.02F, 0.02F, 0.02F);
        njCnkEasyDrawMotion(model, motion, frame);
    } else {
        njTranslate(0, 0, 0, -1.1F);
        njScale(0, 0.02F, 0.02F, 0.02F);
        njCnkEasyDrawObject(model);
    }
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}
