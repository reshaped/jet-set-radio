#include "archives/requests.h"
#include "draw/fade.h"
#include "task/transition.h"
#include "task/factories.h"

void scene_load_editor(Scene *);
void scene_wait_editor(Scene *);
void scene_leave_editor(Scene *);

void scene_load_garage(Scene *scene)
{
    TransitionStep script[] = {{LOAD_SOUND, 56},  {LOAD_SOUND, 57},
                               {LOAD_SOUND, 58},  {LOAD_GARAGE, 0},
                               {LOAD_OPTIONS, 0}, {TRANSITION_END, 0}};
    enter_scene(SCENE_GARAGE);
    prepare_transition(TEXTURE_ALL);
    CREATE_TRANSITION(&scene->task, script);
    uncover_screen();
    show_loading_screen();
    scene->step = scene_start_garage;
}

void scene_start_garage(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        hide_loading_screen();
        create_garage_menu(&scene->task);
        scene->step = scene_wait_garage;
    }
}

void scene_wait_garage(Scene *scene)
{
    if (!find_task(TASK_GARAGE)) {
        scene->step = scene_leave_garage;
    }
}

void scene_leave_garage(Scene *scene)
{
    release_demo_textures(TEXTURE_ALL);
    if (scene->next_task == TASK_EDITOR) {
        release_list_textures(TEXTURE_RELEASE_ALL);
        scene->step = scene_load_editor;
    } else {
        release_list_textures(TEXTURE_RELEASE_ALL);
        prepare_transition(TEXTURE_ALL);
        show_loading_screen();
        scene->step = scene_load_skater;
    }
}

void scene_load_editor(Scene *scene)
{
    TransitionStep script[] = {{LOAD_MARK_EDITOR, 0}, {TRANSITION_END, 0}};
    enter_scene(SCENE_EDITOR);
    CREATE_TRANSITION(&scene->task, script);
    show_loading_screen();
    scene->step = scene_start_editor;
}

void scene_start_editor(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        hide_loading_screen();
        /* the garage menu opens the editor at once, since next_task is
         * TASK_EDITOR */
        create_garage_menu(&scene->task);
        scene->step = scene_wait_editor;
    }
}

void scene_wait_editor(Scene *scene)
{
    if (!find_task(TASK_EDITOR)) {
        scene->step = scene_leave_editor;
    }
}

void scene_leave_editor(Scene *scene)
{
    release_list_textures(TEXTURE_RELEASE_ALL);
    scene->step = scene_load_garage;
    set_next_task(TASK_GARAGE_CAROUSEL);
}
