#include "textures/interface.h"
#include "draw/screen.h"
#include "menu/pause_menu.h"

void init_tutorial_menu(PauseMenu *menu)
{
    menu->state = PAUSE_START;
    menu->x = 24;
    menu->y = 356;
    menu->choice = PAUSE_RESUME;
    menu->parts = tutorial_parts;
    menu->angle = 0;
    menu->frame = 0;
    menu->reserved[0] = 0;
    menu->reserved[1] = 0;
    set_pause_hud_visible(0);
    stop_vibration();
}

#define TUTORIAL_PAUSE
#include "menu/pause_input.h"

extern SpriteList *tutorial_prompt;

void draw_tutorial_menu(PauseMenu *menu)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    int frame;
    MenuPart *part;
    Motion *motion;
    int index = 0;

    init_game_screen(&screen, 500, 350, 230);
    part = menu->parts;
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njCnkSetEasyLightColor(1, 1, 1);
    frame = menu->frame % PAUSE_CYCLE;
    while (part->model) {
        if (menu->state == PAUSE_INTRO) {
            if (part->intro) {
                motion = *part->intro;
            } else {
                motion = 0;
            }
        } else {
            if (part->motion && index == menu->choice) {
                motion = *part->motion;
            } else {
                motion = 0;
            }
        }
        njPushMatrixEx();
        translate(part->position.x, part->position.y, part->position.z);
        scale_matrix(part->scale, part->scale, part->scale);
        if (motion) {
            draw_motion(*part->model, motion, frame, MESH_EASY);
        } else {
            njCnkEasyDrawObject(*part->model);
        }
        njPopMatrixEx();
        ++part;
        ++index;
    }
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
    if (menu->state != PAUSE_INTRO) {
        position_sprites(tutorial_prompt, 0, 0, -1.78F);
        draw_sprites(&tutorial_01_set_000, tutorial_prompt);
    }
}
