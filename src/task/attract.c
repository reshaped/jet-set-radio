/* the scene's steps through the attract run. the attract run replays a
 * recorded run under the title. once the title closes, it can play on alone */
#include "player/skater.h"
#include "draw/ninja_state.h"
#include "task/queue.h"
#include "sound/music.h"
#include "task/trail.h"
#include "task/attract_readiness.h"
#include "save/scene.h"
#include "task/stage.h"
#include "event/attract.h"
#include "sound/stream.h"

int attract_playback;

void scene_wait_attract_skater(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        scene->step = scene_start_attract;
    }
}

void scene_start_attract(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        hide_loading_screen();
        njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
        create_task_with_arg(&scene->task, (TaskCallback)update_attract,
                             (TaskCallback)draw_attract, (TaskInit)init_attract,
                             0, sizeof(AttractTask), TASK_ATTRACT,
                             &scene->selection, 0);
        prepare_transition(TEXTURE_ALL);
        select_music(MUSIC_TITLE);
        scene->step = scene_wait_attract;
    }
}

void scene_wait_attract(Scene *scene)
{
    Task *attract = find_task(TASK_ATTRACT);
    if (!find_task(TASK_TITLE)) {
        if (attract) {
            /* the run ends at once when the next task is one of these
             * five. with any other it plays on until its replay ends, and
             * then the attract task deletes itself */
            switch (scene->next_task) {
            case TASK_PLAY:
            case TASK_SAVE_DIALOG:
            case TASK_GARAGE:
            case TASK_DEMO:
            case TASK_TRAINING:
                delete_task(attract);
                break;
            }
        } else {
            scene->step = scene_leave_attract;
        }
    }
}

void scene_leave_attract(Scene *scene)
{
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    release_list_textures(TEXTURE_RELEASE_ALL);
    request_trail_clear();
    stop_area_loading();
    release_batch_textures(BATCH_STAGE);
    clear_queues();
    switch (scene->next_task) {
    case TASK_PLAY:
        scene->selection.character = SKATER_BEAT;
        scene->selection.stage_group = STAGE_SHIBUYA;
        scene->selection.stage_index = SHIBUYA_INTRO;
        scene->step = scene_load_mission;
        break;
    case TASK_GARAGE:
        scene->step = scene_load_garage;
        break;
    case TASK_SAVE_DIALOG:
        scene->step = scene_prepare_load;
        break;
    case TASK_DEMO:
        scene->step = scene_load_demo;
        select_demo_music();
        break;
    case TASK_TRAINING:
        scene->selection.character = SKATER_BEAT;
        scene->selection.stage_group = STAGE_SHIBUYA;
        scene->selection.stage_index = SHIBUYA_TUTORIAL;
        scene->step = scene_load_mission;
        set_next_task(TASK_PLAY);
        break;
    default:
        scene->step = scene_load_title;
        break;
    }
}
