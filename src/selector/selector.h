/* the European disc's 1ST_READ.BIN, a menu that runs JET_PAL.BIN at 50 Hz or
 * JET.BIN at 60 Hz. it can test 60 Hz first */
#ifndef JGR_SELECTOR_H
#define JGR_SELECTOR_H

#include "game.h"
#include "sound/driver.h"

/* selector_state's values, the indexes of their steps in selector_steps.
 * accepting PAL_50 or PAL_60 in CHOOSE_MODE starts the fade that ends the
 * menu. accepting TEST_60 starts the test. START_TEST switches the display to
 * 60 Hz, and END_TEST switches it back to 50 Hz for CONFIRM_TEST */
enum {
    SETUP,
    START_FADE_IN,
    FADE_IN,
    CHOOSE_MODE,
    CONFIRM_TEST,
    START_FADE_OUT,
    FADE_OUT,
    START_TEST,
    RUN_TEST,
    END_TEST,
    SELECTOR_STEP_COUNT
};

/* selector_choice's values: the buttons, from the left */
enum { PAL_50, PAL_60, TEST_60, SELECTOR_CHOICE_COUNT };
/* a tick is one update, and the menu runs one a frame. IDLE_DIM_TICKS is two
 * minutes at 50 Hz, and TEST_DURATION five seconds at 60 Hz */
enum { IDLE_DIM_TICKS = 6000, TEST_DURATION = 300 };
/* sequences of SYS_SE.MSB, which main loads as sequence bank 0 */
enum { CUE_MOVE, CUE_ACCEPT, CUE_TEST_OVER };

/* the button the cursor is on. when the menu ends, PAL_50 or PAL_60 names the
 * program main runs */
extern int selector_choice;
/* set on the reset chord, an open tray or a sound file that won't open. main
 * then runs neither program and returns to the boot ROM */
extern int selector_finished;
/* main clears it and ends its loop when it is set, but nothing sets it */
extern int selector_interrupted;
extern int selector_frames;

/* the step update_selector runs next */
extern int selector_state;
/* a step returns nonzero to end the menu. only FADE_OUT's does, once the
 * screen is black */
extern int (*selector_steps[SELECTOR_STEP_COUNT])(void);
extern int test_ticks;

/* ticks since a pad last reported a button down, a trigger pressed or a stick
 * off center. read_selector_buttons counts them */
extern unsigned idle_ticks;

/* right_held is whether the last read_selector_buttons found PAD_RIGHT, and
 * left_held whether it found PAD_LEFT */
extern int right_held, left_held;

/* the frame of choice_motions[selector_choice] that draw_selector draws next,
 * and then advances */
extern float cursor_frame;
/* fade_opacity is the black overlay's opacity, from 0 to 1.
 * advance_selector_fade adds fade_speed to it, so a positive speed fades to
 * black. draw_selector clears it while fade_speed is 0 and idle_ticks hasn't
 * passed IDLE_DIM_TICKS */
extern float fade_speed;
extern float fade_opacity;

/* set up Ninja and the display: VGA's mode on a VGA cable, and 50 Hz on any
 * other. selector_language takes the console's language */
void init_selector(void);
void shutdown_selector(void);

/* on the reset chord, set selector_finished and end the menu. otherwise run
 * selector_state's step. it returns nonzero to end the menu */
int update_selector(void);
/* draw the menu or the test card that selector_state calls for, then any
 * fade. START_TEST and END_TEST, which change the display mode, draw nothing */
void draw_selector(void);
/* update and draw a frame, and return 0. once the update ends the menu, call
 * njWaitVSync twice, stop the display and return -1 instead of drawing */
int selector_frame(void);

/* set *buttons to the four controllers' press bits, merged. a stick pushed
 * past 32 right or left adds PAD_RIGHT or PAD_LEFT. a direction the read
 * before found is dropped */
void read_selector_buttons(unsigned *buttons);
/* whether one controller holds the reset chord: A, B, X, Y and Start. a chord
 * split across controllers doesn't count */
int selector_exit_requested(void);

/* load the test card's sheet in START_TEST, and otherwise the button sheet and
 * selector_language's label sheet */
void load_selector_textures(void);

/* add fade_speed to fade_opacity, which a positive speed stops at 1 and a
 * negative one at 0. it returns 1 once fade_opacity stops, or at once for a
 * speed of 0, and 0 otherwise */
int advance_selector_fade(void);
/* draw black over the screen at fade_opacity */
void draw_selector_fade(void);

/* the MIDI port all the menu's sounds play on */
extern SDMIDI selector_midi;
/* start the sound library and the sound driver read from driver, then
 * download the units read from map. load_selector_bank needs the driver it
 * starts. each sets selector_finished and returns on a file that won't open */
void load_selector_driver(const char *driver, const char *map);
void load_selector_bank(const char *name, unsigned type, int bank);
/* stop port, then play bank's sound on it at full volume and centered. the
 * menu's sounds share selector_midi, so each cuts off the one before */
void play_selector_sound(SDMIDI port, int bank, int sound, int priority);

#endif
