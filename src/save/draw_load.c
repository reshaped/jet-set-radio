#include "archives/buffers.h"
#include "timing.h"
/* set ahead of save/draw.h, so it also holds for the inline functions defined
 * there */
#pragma opt_common_subs off
#include "save/draw.h"
#include "draw/screen.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

/* change the dialog as well as draw it. it moves to CARD_CHOOSE_SLOT once the
 * opening's last motion has played, and save->frame advances by MOTION_STEP.
 * the port does neither on its midpoint draw */
void draw_load(SaveTask *save)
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
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njCnkSetEasyLightColor(1, 1, 1);
    njPushMatrix(0);
    translate(save->x, save->y, save->z);
    scale_matrix(save->scale, save->scale, save->scale);
    /* the title is option_title_models' one model, which option_buffer's
     * first pointer names. the dialog draws it unless the save menu runs,
     * which draws it itself */
    if (!find_task(TASK_SAVE_MENU)) {
        njCnkDrawObject(*(Model **)option_buffer);
    }

    switch (save->state) {
    case CARD_OPENING:
        if (animate_once(load_models, load_motions, save->frame) == 1) {
#ifdef NONMATCHING
            if (!port_is_midpoint()) {
                save->state = CARD_CHOOSE_SLOT;
            }
#else
            save->state = CARD_CHOOSE_SLOT;
#endif
        }
        break;
    case CARD_CHOOSE_SLOT:
        draw_slots(save, MODE_LOAD, 0, 1, 0);
        break;
    case CARD_CONFIRM:
        draw_slots(save, MODE_LOAD, 0, 0, 1);
        break;
    case CARD_BEGIN_TRANSFER:
    case CARD_WAIT_TRANSFER:
    case CARD_LEAVE:
    case LOAD_SHOW_RESULT:
    case LOAD_SHOW_ERROR:
    case LOAD_NEXT_GRAFFITI:
    case LOAD_WAIT_GRAFFITI:
    case LOAD_CHECK_NETWORK:
    case LOAD_WAIT_NETWORK:
        draw_slots(save, MODE_LOAD, 0, 0, 0);
        break;
    }
#ifdef NONMATCHING
    if (!port_is_midpoint()) {
        save->frame += MOTION_STEP;
    }
#else
    save->frame += MOTION_STEP;
#endif
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    if (save->state != CARD_OPENING) {
        draw_load_message(save);
    }
}
