#include "menu/retry_menu.h"
#include "draw/screen.h"
#include "draw/fade.h"
#include "menu/menu_render.h"
#include "task/stage.h"

extern Model *retry_to_garage_model, *retry_restart_model,
    *retry_to_title_model;
extern KeyMotion *retry_to_garage_enter_motion, *retry_restart_enter_motion,
    *retry_to_title_enter_motion;
extern KeyMotion *retry_to_garage_loop_motion, *retry_restart_loop_motion,
    *retry_to_title_loop_motion;

void draw_retry_choice(int frame, int choice)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    int elapsed;
    Model *exit;
    KeyMotion *exit_motion;
    Model *restart;
    KeyMotion *restart_motion;
    float scale, depth;
    depth = -1.1F;
    scale = 0.022F;

#ifdef NONMATCHING
    if (!retry_restart_enter_motion ||
        retry_restart_enter_motion->frames <= 0) {
        return;
    }
#endif
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1 / scale, 0.5F / scale);
    njCnkSetEasyLightColor(1, 1, 1);
    restart_motion = retry_restart_enter_motion;
    restart = retry_restart_model;
    if (frame < restart_motion->frames) {
        elapsed = frame;
        if (get_stage_id()) {
            exit = retry_to_garage_model;
            exit_motion = retry_to_garage_enter_motion;
        } else {
            exit = retry_to_title_model;
            exit_motion = retry_to_title_enter_motion;
        }
    } else {
        elapsed = frame - restart_motion->frames;
        restart_motion = retry_restart_loop_motion;
        if (get_stage_id()) {
            exit = retry_to_garage_model;
            exit_motion = retry_to_garage_loop_motion;
        } else {
            exit = retry_to_title_model;
            exit_motion = retry_to_title_loop_motion;
        }
    }

    njPushMatrix(0);
    njTranslate(0, 0, 0, depth);
    njScale(0, scale, scale, scale);
#ifdef NONMATCHING
    if (exit_motion && exit_motion->frames > 0 &&
        (choice != RETRY_RESTART || frame < exit_motion->frames)) {
#else
    if ((choice != RETRY_RESTART || frame < exit_motion->frames) &&
        exit_motion) {
#endif
        njCnkEasyDrawMotion(exit, exit_motion, elapsed % exit_motion->frames);
    } else {
        njCnkEasyDrawObject(exit);
    }
    njPopMatrix(1);
    njTranslate(0, 0, 0, depth);
    njScale(0, scale, scale, scale);
#ifdef NONMATCHING
    if (restart_motion && restart_motion->frames > 0 &&
        (choice == RETRY_RESTART || frame < restart_motion->frames)) {
#else
    if ((choice == RETRY_RESTART || frame < restart_motion->frames) &&
        restart_motion) {
#endif
        njCnkEasyDrawMotion(restart, restart_motion,
                            elapsed % restart_motion->frames);
    } else {
        njCnkEasyDrawObject(restart);
    }
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}

#pragma opt_common_subs off
void destroy_retry_menu(RetryMenu *menu)
{
    if (find_task(TASK_FADE) && menu->choice == RETRY_TITLE) {
        delete_task(find_task(TASK_FADE));
    }
}
