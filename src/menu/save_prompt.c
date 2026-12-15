#include "save/scene.h"
#include "sound/playback.h"
#include "task/scene.h"
#include "game.h"
#include "input/input.h"
#include "text/text.h"

/* SavePrompt's selected holds 1 on yes and 0 on no */
#define SAVE_PROMPT_YES 1

void init_save_prompt(Task *task)
{
    SavePrompt *prompt = (SavePrompt *)task;
    prompt->step = 0;
    prompt->selected = SAVE_PROMPT_YES;
    prompt->last_stick_length = 0.0F;
}

/* the prompt follows a stage's results. deleting it requests SCENE_SAVE on
 * yes and SCENE_GARAGE on no */
void destroy_save_prompt(Task *task)
{
    SavePrompt *prompt = (SavePrompt *)task;
    if (prompt->selected) {
        request_scene(SCENE_SAVE);
    } else {
        request_scene(SCENE_GARAGE);
    }
}

void update_save_prompt(Task *task)
{
    SavePrompt *prompt = (SavePrompt *)task;
    unsigned direction = stick_direction(0);

    if (buttons[0].pressed & (PAD_A | PAD_START)) {
        delete_task(task);
        PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
    } else if (buttons[0].pressed & (PAD_LEFT | PAD_RIGHT)) {
        prompt->selected = 1 - prompt->selected;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    } else if (prompt->last_stick_length + 0.5F < sticks[0].length &&
               ((direction & STICK_DIR_POS_X) ||
                (direction & STICK_DIR_NEG_X))) {
        prompt->selected = 1 - prompt->selected;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    }
    prompt->last_stick_length = sticks[0].length;
}

#pragma opt_common_subs off
void draw_save_prompt(Task *task)
{
    SavePrompt *prompt = (SavePrompt *)task;
    set_text_font(0);
    draw_text(224, 228, -0.05F, (*save_text[0])[language], 0xffffffff);
    if (prompt->selected) {
        draw_text(224, 264, -0.05F, (*save_text[1])[language], 0xffffffff);
        draw_text(344, 264, -0.05F, (*save_text[2])[language], 0xff808080);
    } else {
        int yes_y = 264;
        draw_text(224, yes_y, -0.05F, (*save_text[1])[language], 0xff808080);
        draw_text(344, 264, -0.05F, (*save_text[2])[language], 0xffffffff);
    }
}
