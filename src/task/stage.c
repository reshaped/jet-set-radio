#include "task/trail.h"
#include "task/queue.h"
#include "task/attract_readiness.h"
#include "archives/requests.h"
#include "task/stage_task.h"
#include "draw/fade.h"

void scene_wait_stage(Scene *);
void scene_leave_stage(Scene *);

void scene_load_promo(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        TransitionStep steps[] = {{LOAD_PROMO, 1}, {TRANSITION_END, 0}};
        CREATE_TRANSITION(&scene->task, steps);
        scene->step = scene_start_stage;
    }
}

void scene_start_stage(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        create_task_with_arg(&scene->task, update_stage, 0, init_stage,
                             destroy_stage, sizeof(StageTask), TASK_STAGE_RUN,
                             &scene->selection, TASK_WHEN_DISABLED);
        scene->selection.replay_status = 0;
        scene->step = scene_wait_stage;
    }
}

void scene_wait_stage(Scene *scene)
{
    if (!find_task(TASK_STAGE_RUN)) {
        scene->step = scene_leave_stage;
    }
}

void scene_leave_stage(Scene *scene)
{
    release_list_textures(TEXTURE_RELEASE_ALL);
    request_trail_clear();
    stop_area_loading();
    release_batch_textures(BATCH_STAGE);
    clear_queues();
    release_demo_textures(TEXTURE_ALL);
    if (requested_scene() == SCENE_STAGE) {
        scene->step = scene_load_mission;
    } else if (requested_scene() == SCENE_OPENING) {
        scene->step = scene_load_opening;
    } else if (requested_scene() == SCENE_TITLE_LOAD) {
        scene->step = scene_load_title;
        clear_fade();
    } else if (requested_scene() == SCENE_TITLE) {
        scene->step = scene_enter_title;
    } else if (requested_scene() == SCENE_DEMO) {
        scene->step = scene_load_demo;
    } else if (requested_scene() == SCENE_ENDING) {
        scene->step = scene_start_ending;
    } else if (requested_scene() == SCENE_SAVE_PROMPT) {
        scene->step = scene_load_save_prompt;
    } else {
        scene->step = scene_load_garage;
    }
}
