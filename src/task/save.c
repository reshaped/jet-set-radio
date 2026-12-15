#include "player/skater.h"
#include "task/stage.h"
#include "event/demo_sequence.h"
#include "task/trail.h"
#include "sound/playback.h"
#include "draw/fade.h"
#include "task/demo.h"
#include "task/transition.h"
#include "task/factories.h"
#include "game.h"
#include "input/input.h"
#include "text/text.h"

int save_selected = 1;
float last_stick_length;

void scene_offer_save(Scene *scene);

void scene_load_demo(Scene *scene)
{
    int group;
    enter_scene(SCENE_DEMO);
    group = scene->selection.stage_group;
    if (!prepare_demo(group, scene->selection.stage_index)) {
        scene->step = scene_finish_demo;
    } else {
        show_loading_screen();
        scene->step = scene_start_demo;
    }
}

void scene_start_demo(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        hide_loading_screen();
        play_demo(&scene->task);
        scene->step = scene_wait_demo;
    }
}

void scene_wait_demo(Scene *scene)
{
    Demo demo;
    if (!find_task(TASK_DEMO) && lookup_demo(ended_demo(), &demo)) {
        if (demo.flags & DEMO_SAVE) {
            scene->step = scene_offer_save;
        } else if (demo_skipped && demo.next != -1) {
            scene->step = scene_offer_save;
        } else {
            scene->step = scene_finish_demo;
        }
    }
}

#define SELECTED_COLOR 0xffffffff
#define UNSELECTED_COLOR 0xff808080
/* how much longer than last tick the stick must be to move the choice */
#define STICK_PUSH 0.5F

/* with common subexpressions off, each draw_text call below loads its own
 * constants rather than reusing another call's */
#pragma opt_common_subs off
void scene_offer_save(Scene *scene)
{
    unsigned direction = stick_direction(0);
    if (buttons[0].pressed & PAD_A) {
        clear_fade();
        PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        if (save_selected) {
            request_scene(SCENE_SAVE);
        } else {
            request_scene(SCENE_GARAGE);
        }
        scene->step = scene_finish_demo;
    } else if ((buttons[0].pressed & PAD_RIGHT) ||
               (buttons[0].pressed & PAD_LEFT)) {
        save_selected = !save_selected;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    } else if (last_stick_length + STICK_PUSH < sticks[0].length &&
               ((direction & STICK_DIR_POS_X) ||
                (direction & STICK_DIR_NEG_X))) {
        save_selected = !save_selected;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    }
    last_stick_length = sticks[0].length;

    draw_text(PROMPT_LEFT, PROMPT_QUESTION_Y, PROMPT_DEPTH,
              (*save_text[0])[language], SELECTED_COLOR);
    if (save_selected) {
        draw_text(PROMPT_LEFT, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                  (*save_text[1])[language], SELECTED_COLOR);
        draw_text(PROMPT_NO_X, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                  (*save_text[2])[language], UNSELECTED_COLOR);
    } else {
        int yes_y = PROMPT_ANSWER_Y;
        draw_text(PROMPT_LEFT, yes_y, PROMPT_DEPTH, (*save_text[1])[language],
                  UNSELECTED_COLOR);
        draw_text(PROMPT_NO_X, PROMPT_ANSWER_Y, PROMPT_DEPTH,
                  (*save_text[2])[language], SELECTED_COLOR);
    }
}

#pragma opt_common_subs reset

void scene_finish_demo(Scene *scene)
{
    Demo demo;
    release_list_textures(TEXTURE_RELEASE_ALL);
    request_trail_clear();
    if (lookup_demo(ended_demo(), &demo) && demo.next != -1 && !demo_skipped) {
        play_next_demo(demo.next);
        scene->step = scene_start_demo;
        return;
    }
    demo_skipped = 0;
    switch (requested_scene()) {
    case SCENE_SAVE:
        scene->step = scene_prepare_save;
        break;
    case SCENE_GARAGE:
        scene->step = scene_load_garage;
        break;
    case SCENE_STAGE:
        scene->selection.character = SKATER_BEAT;
        scene->selection.stage_group = STAGE_SHIBUYA;
        scene->selection.stage_index = SHIBUYA_INTRO;
        scene->step = scene_load_mission;
        break;
    case SCENE_TITLE_LOAD:
        scene->step = scene_load_title;
        break;
    default:
        for (;;) {
        }
    }
}
