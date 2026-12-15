#include "menu/pause_menu.h"
#include "draw/screen.h"
#include "save/settings.h"

void njClearMatrix(void);

/* after the intro, the choice the cursor is on loops its motion. the other
 * choices hold their first frame. a part with no motion stands still */
void draw_pause_parts(PauseMenu *menu)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    float frame;
    MenuPart *part;
    Motion *motion;

#ifdef NONMATCHING
    if (!menu->parts || menu->parts->scale == 0) {
        return;
    }
#else
    find_task(TASK_PLAYER);
#endif
    init_game_screen(&screen, 500, 350, 230);
    part = menu->parts;
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1 / menu->parts->scale,
                               0.5F / menu->parts->scale);
    njCnkSetEasyLightColor(1, 1, 1);
    njPushMatrix(0);
    while (part->model) {
        if (menu->state == PAUSE_INTRO) {
            if (part->intro) {
                motion = *part->intro;
            } else {
                motion = 0;
            }
            frame = menu->frame % PAUSE_CYCLE;
        } else {
            if (part->motion) {
                motion = *part->motion;
            } else {
                motion = 0;
            }
            frame = 0;
        }
        njClearMatrix();
        if (part->type == PAUSE_BALANCE) {
            translate(part->position.x + game_settings.sound_balance * 0.45F +
                          (-0.25F),
                      part->position.y, part->position.z);
        } else if (part->type == PAUSE_BALANCE_METER) {
            translate(part->position.x + 0.1F, part->position.y + 0.09F,
                      part->position.z);
        } else {
            translate(part->position.x, part->position.y, part->position.z);
        }
        if (part->type == PAUSE_BALANCE_METER) {
            scale_matrix(
                part->scale * (game_settings.sound_balance * 0.55F + 0.3F),
                part->scale * (game_settings.sound_balance * 0.5F + 0.5F),
                part->scale);
        } else {
            scale_matrix(part->scale, part->scale, part->scale);
        }
        if (part->type == PAUSE_RESUME || part->type == PAUSE_QUIT ||
            part->type == PAUSE_BALANCE) {
            if (get_stage_id() || part->type != PAUSE_QUIT) {
                if (part->type == menu->choice) {
                    if (motion) {
                        draw_easy_motion_offset(*part->model, motion,
                                                menu->frame % PAUSE_CYCLE, 0, 0,
                                                1);
                    } else {
                        draw_easy_model_depth(*part->model, -0.5F);
                    }
                } else {
                    if (motion) {
                        draw_easy_motion_offset(*part->model, motion, frame, 0,
                                                0, 1);
                    } else {
                        draw_easy_model_depth(*part->model, -0.5F);
                    }
                }
            }
            ++part;
        } else if (part->type == PAUSE_BALANCE_TRACK) {
            if (motion) {
                draw_easy_motion_offset(*part->model, motion,
                                        menu->frame % PAUSE_CYCLE, 0, 0, 1);
            } else {
                draw_easy_model_depth(*part->model, -0.5F);
            }
            ++part;
        } else {
            if (motion) {
                draw_easy_motion_offset(*part->model, motion,
                                        menu->frame % PAUSE_CYCLE, 0, 0, 1);
            } else {
                draw_easy_model_depth(*part->model, -0.5F);
            }
            ++part;
        }
    }
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}
