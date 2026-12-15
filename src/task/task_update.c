#include "task/scene.h"
#include "save/scene.h"
#include "graffiti/graffiti_reader.h"
#include "draw/ninja_state.h"
#include "task/transition_call.h"
#include "task/transition_tables.h"
#include "vmu/lcd.h"
#include "input/input.h"
#include "timing.h"

enum {
    MAIN_START = 0,
    MAIN_MONITOR = 1,
    MAIN_RESET = 2,
    MAIN_RESET_DELAY = 3,
    MAIN_LOAD_REPLAY = 4,
    MAIN_WAIT_REPLAY = 5,
    MAIN_PREPARE_TITLE = 6,
    MAIN_RESTART_TITLE = 7
};

enum {
    IDLE_TICKS = 300 * GAME_TICKS_PER_SECOND,
    RESET_TICKS = 30,
    RESET_BUTTONS = PAD_A | PAD_B | PAD_X | PAD_Y | PAD_START
};

void request_reset(void)
{
    MainTask *main = (MainTask *)find_task(TASK_MAIN);
    if (main) {
        main->reset_requested = 1;
    }
}

void main_task_init(MainTask *main)
{
    main->state = MAIN_START;
    main->timer = 0;
    main->reset_requested = 0;
    main->sequence = 0;
}

void main_task_update(MainTask *main)
{
    Scene *scene;
    unsigned mask;

    switch (main->state) {
    case MAIN_START:
        main->state = MAIN_MONITOR;
        break;
    case MAIN_MONITOR:
        if (input_active()) {
            main->timer = 0;
        } else if (idle_allowed()) {
            /* timer is an int, so even PAL50's MOTION_STEP of 1.2 adds 1 */
            main->timer += MOTION_STEP;
            if (main->timer > IDLE_TICKS && !find_task(TASK_IDLE)) {
                start_idle(&main->task);
            }
        } else {
            main->timer = 0;
        }
        mask = RESET_BUTTONS;
        /* the volatile cast makes the compiler read held from memory here */
        if (((((volatile Buttons *)buttons)->held & mask) == mask ||
             main->reset_requested) &&
            can_leave_card_menu()) {
            main->state = MAIN_RESET;
        } else {
            break;
        }
        /* fall through */
    case MAIN_RESET:
        reset_game(main);
        main->timer = 0;
        main->state = MAIN_RESET_DELAY;
        break;
    case MAIN_RESET_DELAY:
        if (++main->timer > RESET_TICKS) {
            main->timer = 0;
            main->state = MAIN_LOAD_REPLAY;
        }
        break;
    case MAIN_LOAD_REPLAY: {
        /* run the title cycle district's row of attract_replays. reset_game
         * has moved the cycle on already */
        ReplayScripts scripts = attract_replays;
        unsigned index;

        prepare_transition(TEXTURE_ALL);
        if (find_task(TASK_TRANSITION)) {
            for (;;) {
            }
        }
        index = main->sequence;
        /* attract_replays.rows[index], a row of nine steps */
        START_TRANSITION(&main->task, LOCAL_STEPS(scripts) +
                                          ((index << 3) + (unsigned)index) *
                                              sizeof(TransitionStep));
        show_loading_screen();
        main->state = MAIN_WAIT_REPLAY;
        break;
    }
    case MAIN_WAIT_REPLAY:
        if (!find_task(TASK_TRANSITION)) {
            main->state = MAIN_PREPARE_TITLE;
        }
        break;
    case MAIN_PREPARE_TITLE:
        main->state = MAIN_RESTART_TITLE;
        break;
    case MAIN_RESTART_TITLE:
        scene = (Scene *)create_task(&main->task, (TaskCallback)scene_update, 0,
                                     (TaskCallback)scene_init, 0, sizeof(Scene),
                                     TASK_SCENE, TASK_WHEN_DISABLED);
        scene->selection.sequence = main->sequence;
        if (!find_task(TASK_GRAFFITI_READER)) {
            graffiti_reader = create_graffiti_reader(&scene->task);
        }
        set_lcd_mode(LCD_DEFAULT);
        njSetBackColor(LOADING_GREEN, LOADING_GREEN, LOADING_GREEN);
        scene->step = scene_enter_title;
        main->state = MAIN_START;
        break;
    }
}
