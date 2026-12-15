#include "event/demo_sequence.h"
#include "task/trail.h"
#include "task/factories.h"
#include "event/demo_ending.h"
#include "sound/playback.h"
#include "input/input.h"
#include "game.h"
#include "text/text.h"

#define ENDING_LAST_DEMO_ID 26

static float last_stick_length;

void ending_last_demo(DemoEnding *ending)
{
    switch (ending->step) {
    case ENDING_DEMO_LOAD:
        if (!find_task(TASK_TRANSITION)) {
            play_next_demo(ENDING_LAST_DEMO_ID);
            ending->step = ENDING_DEMO_PLAY;
        }
        break;
    case ENDING_DEMO_PLAY:
        if (!find_task(TASK_TRANSITION)) {
            play_demo(&ending->task);
            ending->step = ENDING_DEMO_WAIT;
        }
        break;
    case ENDING_DEMO_WAIT:
        if (!find_task(TASK_DEMO)) {
            ending->step = ENDING_DEMO_RELEASE;
        }
        break;
    case ENDING_DEMO_RELEASE:
        release_list_textures(TEXTURE_RELEASE_ALL);
        request_trail_clear();
        ending->step = ENDING_DEMO_FINISH;
        break;
    case ENDING_DEMO_FINISH:
        set_ending_state(ending, ENDING_SAVE);
        break;
    }
}

enum EndingSaveStep {
    ENDING_SAVE_LOAD = 0,
    ENDING_SAVE_WAIT = 1,
    ENDING_SAVE_CHOOSE = 2,
    ENDING_SAVE_RELEASE = 3
};

/* the prompt's answer, nonzero for the save scene, kept as the command of
 * demo_save_choice. it starts as LOAD_TITLE, so the first prompt opens on
 * save. the prompt changes it only once its script has run, and nothing
 * resets it. once the garage is chosen, a later prompt opens on the
 * garage. its script then runs LOAD_LOGO where the first ran LOAD_TITLE */
#define SAVE_SELECTED demo_save_choice.command

#pragma opt_common_subs off
void ending_save_prompt(DemoEnding *ending)
{
    unsigned direction = stick_direction(0);
    switch (ending->step) {
    case ENDING_SAVE_LOAD:
        if (!find_task(TASK_TRANSITION)) {
#ifdef __MWERKS__
            CREATE_TRANSITION(&ending->task, &demo_save_steps);
#else
            TransitionStep steps[6];
            int i;
            steps[0] = demo_save_steps;
            steps[1] = demo_save_choice;
            for (i = 0; i < 4; ++i) {
                steps[i + 2] = demo_stage1_load.steps[i];
            }
            CREATE_TRANSITION(&ending->task, steps);
#endif
            ending->step = ENDING_SAVE_WAIT;
        }
        break;
    case ENDING_SAVE_WAIT:
        if (!find_task(TASK_TRANSITION)) {
            ending->step = ENDING_SAVE_CHOOSE;
        }
        break;
    case ENDING_SAVE_CHOOSE:
        if (buttons[0].pressed & PAD_A) {
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            if (SAVE_SELECTED) {
                request_scene(SCENE_SAVE);
            } else {
                request_scene(SCENE_GARAGE);
            }
            ending->step = ENDING_SAVE_RELEASE;
        } else if ((buttons[0].pressed & PAD_RIGHT) ||
                   (buttons[0].pressed & PAD_LEFT)) {
            SAVE_SELECTED = !SAVE_SELECTED;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (last_stick_length + PROMPT_STICK_PUSH < sticks[0].length &&
                   ((direction & STICK_DIR_POS_X) ||
                    (direction & STICK_DIR_NEG_X))) {
            SAVE_SELECTED = !SAVE_SELECTED;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
        last_stick_length = sticks[0].length;
        draw_text(PROMPT_LEFT, PROMPT_QUESTION_Y, PROMPT_DEPTH,
                  (*save_text[0])[language], PROMPT_WHITE);
        if (SAVE_SELECTED) {
            draw_text(PROMPT_LEFT, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                      (*save_text[1])[language], PROMPT_WHITE);
            draw_text(PROMPT_NO_X, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                      (*save_text[2])[language], PROMPT_GRAY);
        } else {
            int yes_y = PROMPT_ANSWER_Y;
            draw_text(PROMPT_LEFT, yes_y, PROMPT_DEPTH,
                      (*save_text[1])[language], PROMPT_GRAY);
            draw_text(PROMPT_NO_X, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                      (*save_text[2])[language], PROMPT_WHITE);
        }
        break;
    case ENDING_SAVE_RELEASE:
        release_list_textures(TEXTURE_RELEASE_ALL);
        set_ending_state(ending, ENDING_FINISH);
        break;
    }
}
