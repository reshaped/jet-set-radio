#include "system/display.h"
#include "selector.h"
#include "assets.h"
#include "input/input.h"

/* FADE_STEP is the opacity a fade or the idle dim changes by each tick. a fade
 * lasts 50 ticks. the idle dim stops at IDLE_OPACITY. a fade out holds the
 * cursor at PULSE_PEAK_FRAME, where the pulse (assets.c) is largest */
#define FADE_STEP 0.02F
#define IDLE_OPACITY 0.75F
#define PULSE_PEAK_FRAME 14.0F

int setup_selector(void)
{
    cursor_frame = 0.0F;
    switch (selector_language) {
    case LANGUAGE_FRENCH:
        choice_models[TEST_60] = &french_test_model;
        choice_motions[TEST_60] = &french_test_motion;
        break;
    case LANGUAGE_SPANISH:
        choice_models[TEST_60] = &spanish_test_model;
        choice_motions[TEST_60] = &spanish_test_motion;
        break;
    }
    load_selector_textures();
    selector_state = START_FADE_IN;
    fade_speed = -FADE_STEP;
    fade_opacity = 1.0F;
    return 0;
}

int start_selector_fade_in(void)
{
    fade_speed = -FADE_STEP;
    fade_opacity = 1.0F;
    selector_state = FADE_IN;
    return 0;
}

int fade_in_selector(void)
{
    if (advance_selector_fade()) {
        selector_state = CHOOSE_MODE;
        fade_speed = 0.0F;
    }
    return 0;
}

static inline void dim_when_idle(void)
{
    if (idle_ticks > IDLE_DIM_TICKS) {
        fade_opacity += FADE_STEP;
        if (fade_opacity > IDLE_OPACITY) {
            fade_opacity = IDLE_OPACITY;
        }
    }
}

int choose_selector_mode(void)
{
    unsigned buttons;

    read_selector_buttons(&buttons);
    if (buttons & (PAD_A | PAD_START)) {
        if (selector_choice == TEST_60) {
            selector_state = START_TEST;
        } else {
            selector_state = START_FADE_OUT;
        }
        play_selector_sound(selector_midi, 0, CUE_ACCEPT, 0);
    } else if (buttons & PAD_RIGHT) {
        if (++selector_choice >= SELECTOR_CHOICE_COUNT) {
            selector_choice = PAL_50;
        }
        cursor_frame = 0.0F;
        play_selector_sound(selector_midi, 0, CUE_MOVE, 1);
    } else if (buttons & PAD_LEFT) {
        if (--selector_choice < 0) {
            selector_choice = TEST_60;
        }
        cursor_frame = 0.0F;
        play_selector_sound(selector_midi, 0, CUE_MOVE, 1);
    }
    dim_when_idle();
    return 0;
}

/* A puts the cursor on PAL_60 and B on PAL_50. either returns to CHOOSE_MODE,
 * where A or Start accepts the choice */
int confirm_selector_test(void)
{
    unsigned buttons;

    read_selector_buttons(&buttons);
    if (buttons & PAD_A) {
        selector_choice = PAL_60;
        selector_state = CHOOSE_MODE;
        play_selector_sound(selector_midi, 0, CUE_ACCEPT, 0);
    } else if (buttons & PAD_B) {
        selector_choice = PAL_50;
        selector_state = CHOOSE_MODE;
        play_selector_sound(selector_midi, 0, CUE_ACCEPT, 0);
    }
    dim_when_idle();
    return 0;
}

int start_selector_fade_out(void)
{
    fade_speed = FADE_STEP;
    fade_opacity = 0.0F;
    selector_state = FADE_OUT;
    cursor_frame = PULSE_PEAK_FRAME;
    return 0;
}

int fade_out_selector(void)
{
    cursor_frame = PULSE_PEAK_FRAME;
    if (advance_selector_fade()) {
        fade_speed = 0.0F;
        return 1;
    }
    return 0;
}

static inline void change_mode(int mode)
{
    njFlipFrameBuffer();
    njFlipFrameBuffer();
    njStopDisplay();
    njReleaseTextureAll();
    njChangeSystem(mode, FRAMEBUFFER_RGB565, FLIP_EVERY_VBLANK);
    njInitVertexBuffer(250000, 150000, -100000, 100000, 50000);
    load_selector_textures();
}

int start_selector_test(void)
{
    test_ticks = 0;
    change_mode(VIDEO_60_HZ);
    selector_state = RUN_TEST;
    return 0;
}

int run_selector_test(void)
{
    if (++test_ticks > TEST_DURATION) {
        selector_state = END_TEST;
        play_selector_sound(selector_midi, 0, CUE_TEST_OVER, 0);
    }
    return 0;
}

int end_selector_test(void)
{
    change_mode(VIDEO_50_HZ);
    selector_state = CONFIRM_TEST;
    return 0;
}

int (*selector_steps[SELECTOR_STEP_COUNT])(void) = {
    setup_selector,       start_selector_fade_in, fade_in_selector,
    choose_selector_mode, confirm_selector_test,  start_selector_fade_out,
    fade_out_selector,    start_selector_test,    run_selector_test,
    end_selector_test,
};
