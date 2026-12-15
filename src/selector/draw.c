#include "selector.h"
#include "assets.h"
#include "menu/menu_render.h"

/* the pulse frames a draw advances, so the 30-frame pulse takes 60 draws */
#define PULSE_STEP 0.5F

/* copy propagation is off for draw_selector, the file's one function */
#pragma opt_propagation off
void draw_selector(void)
{
    int i;

    if (selector_state == START_TEST || selector_state == END_TEST) {
        return;
    }
    njPushMatrixEx();
    njTranslate(0, 0.0F, 0.0F, -55.0F);
    if (selector_state == RUN_TEST) {
        njSetTexture(test_textures);
        njCnkEasyDrawObject(&test_screen);
    } else if (selector_state >= START_FADE_IN) {
        njSetTexture(menu_textures);
        njCnkEasyDrawObject(&menu_background);
        njCnkEasyDrawObject(&menu_title);
        for (i = 0; i < SELECTOR_CHOICE_COUNT; ++i) {
            if (i == selector_choice && selector_state != CONFIRM_TEST) {
                njCnkEasyDrawMotion(choice_models[i], choice_motions[i],
                                    cursor_frame);
                cursor_frame += PULSE_STEP;
                if (choice_motions[i]->frames <= cursor_frame) {
                    cursor_frame = 0.0F;
                }
            } else {
                njCnkEasyDrawObject(choice_models[i]);
            }
        }
        njSetTexture(language_textures[selector_language]);
        if (selector_state == CONFIRM_TEST) {
            njCnkEasyDrawObject(confirmation_label[selector_language]);
        } else if (selector_choice == TEST_60) {
            njCnkEasyDrawObject(test_label[selector_language]);
        } else if (selector_choice == PAL_60) {
            njCnkEasyDrawObject(ntsc_label[selector_language]);
        } else {
            njCnkEasyDrawObject(pal_label[selector_language]);
        }
    }
    njPopMatrixEx();
    if (fade_speed != 0.0F || idle_ticks > IDLE_DIM_TICKS) {
        draw_selector_fade();
    } else {
        fade_opacity = 0.0F;
    }
}
