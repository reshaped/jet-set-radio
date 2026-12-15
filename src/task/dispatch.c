#include "task/trail.h"
#include "archives/requests.h"
#include "save/scene.h"
#include "task/transition.h"
#include "task/factories.h"

void scene_wait_load(Scene *);
void scene_leave_load(Scene *);
void scene_wait_save(Scene *);
void scene_leave_save(Scene *);
void scene_start_save_prompt(Scene *);
void scene_wait_save_prompt(Scene *);
void scene_leave_save_prompt(Scene *);

void scene_update(Scene *scene)
{
    scene->step(scene);
}

void scene_prepare_load(Scene *scene)
{
    TransitionStep script[] = {{LOAD_OPTIONS_FONT, 0}, {TRANSITION_END, 0}};
    enter_scene(SCENE_LOAD);
    CREATE_TRANSITION(&scene->task, script);
    show_loading_screen();
    scene->step = scene_start_load;
}

void scene_start_load(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        hide_loading_screen();
        create_save_dialog(&scene->task, MODE_LOAD);
        scene->step = scene_wait_load;
    }
}

void scene_wait_load(Scene *scene)
{
    if (!find_task(TASK_SAVE_DIALOG)) {
        scene->step = scene_leave_load;
    }
}

void scene_leave_load(Scene *scene)
{
    release_list_textures(TEXTURE_RELEASE_ALL);
    release_batch_textures(BATCH_STAGE);
    switch (requested_scene()) {
    case SCENE_OPENING:
        scene->step = scene_load_opening;
        break;
    case SCENE_TITLE:
        scene->step = scene_enter_title;
        break;
    case SCENE_GARAGE:
        scene->step = scene_load_garage;
        break;
    case SCENE_TITLE_LOAD:
        scene->step = scene_load_title;
        break;
    default:
        for (;;) {
        }
    }
}

void scene_prepare_save(Scene *scene)
{
    TransitionStep script[] = {{LOAD_OPTIONS_FONT, 0}, {TRANSITION_END, 0}};
    enter_scene(SCENE_SAVE);
    CREATE_TRANSITION(&scene->task, script);
    show_loading_screen();
    scene->step = scene_start_save;
}

void scene_start_save(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        hide_loading_screen();
        create_save_dialog(&scene->task, MODE_SAVE);
        scene->step = scene_wait_save;
    }
}

void scene_wait_save(Scene *scene)
{
    if (!find_task(TASK_SAVE_DIALOG)) {
        scene->step = scene_leave_save;
    }
}

void scene_leave_save(Scene *scene)
{
    release_list_textures(TEXTURE_RELEASE_ALL);
    release_batch_textures(BATCH_STAGE);
    switch (previous_scene()) {
    case SCENE_TITLE:
        scene->step = scene_enter_title;
        break;
    case SCENE_ENDING:
        scene->step = scene_load_opening;
        break;
    case SCENE_GARAGE:
    case SCENE_DEMO:
    case SCENE_SAVE_PROMPT:
        scene->step = scene_load_garage;
        break;
    default:
        scene->step = scene_load_opening;
        break;
    }
}

void scene_start_ending(Scene *scene)
{
    enter_scene(SCENE_ENDING);
    create_demo_ending(&scene->task);
    scene->step = scene_wait_ending;
}

void scene_wait_ending(Scene *scene)
{
    if (!find_task(TASK_ENDING)) {
        scene->step = scene_leave_ending;
    }
}

void scene_leave_ending(Scene *scene)
{
    release_list_textures(TEXTURE_RELEASE_ALL);
    request_trail_clear();
    if (requested_scene() == SCENE_SAVE) {
        scene->step = scene_prepare_save;
    } else {
        scene->step = scene_load_opening;
    }
}

void scene_load_save_prompt(Scene *scene)
{
    TransitionStep script[] = {{LOAD_FONT_MAIN, 0}, {TRANSITION_END, 0}};
    enter_scene(SCENE_SAVE);
    if (!find_task(TASK_TRANSITION)) {
        CREATE_TRANSITION(&scene->task, script);
        enter_scene(SCENE_SAVE_PROMPT);
        scene->step = scene_start_save_prompt;
    }
}

void scene_start_save_prompt(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        Task *task = find_task(TASK_FADE);
        if (task) {
            delete_task(task);
        }
        create_save_prompt(&scene->task);
        scene->step = scene_wait_save_prompt;
    }
}

void scene_wait_save_prompt(Scene *scene)
{
    if (!find_task(TASK_SAVE_PROMPT)) {
        scene->step = scene_leave_save_prompt;
    }
}

void scene_leave_save_prompt(Scene *scene)
{
    release_list_textures(TEXTURE_RELEASE_ALL);
    if (requested_scene() == SCENE_SAVE) {
        scene->step = scene_prepare_save;
    } else {
        scene->step = scene_load_garage;
    }
}
