#include "task/attract_readiness.h"
#include "task/queue.h"
#include "task/transition_tables.h"
#include "draw/ninja_state.h"
#include "task/trail.h"
#include "task/transition_call.h"
#include "event/demo_ending.h"
#include "event/demo_replay.h"
#include "draw/fade.h"

enum EndingReplayStep {
    CREDITS_LOAD_STAGE = 0,
    CREDITS_LOAD_MISSION = 1,
    CREDITS_LOAD_SET = 2,
    CREDITS_LOAD_AREA = 3,
    CREDITS_LOAD_SKATER = 4,
    CREDITS_LOAD_REPLAY = 5,
    CREDITS_START_REPLAY = 6,
    CREDITS_WAIT_REPLAY = 7,
    CREDITS_RELEASE = 8,
    CREDITS_FINISH = 9
};

void ending_replay(DemoEnding *ending)
{
    DemoPair stage = demo_stage_steps;
    DemoPair replay = demo_replay_steps;
    Scene *scene;
    unsigned group;
    int data;

    switch (ending->step) {
    case CREDITS_LOAD_STAGE:
        scene = (Scene *)find_task(TASK_SCENE);
        scene->selection.stage_group = STAGE_SHIBUYA;
        scene->selection.stage_index = 1;
        scene->selection.sequence = 0;
        CREATE_TRANSITION(&ending->task, stage.steps);
        uncover_screen();
        show_loading_screen();
        ending->step = CREDITS_LOAD_MISSION;
        break;
    case CREDITS_LOAD_MISSION:
        if (!find_task(TASK_TRANSITION)) {
            CREATE_TRANSITION(&ending->task, stage_groups[STAGE_FINAL][1]);
            ending->step = CREDITS_LOAD_SET;
        }
        break;
    case CREDITS_LOAD_SET:
        if (!find_task(TASK_TRANSITION)) {
            int index = stage_variant();
            START_TRANSITION(&ending->task, stage_variants[index]);
            ending->step = CREDITS_LOAD_AREA;
        }
        break;
    case CREDITS_LOAD_AREA:
        if (!find_task(TASK_TRANSITION)) {
            group = ((Scene *)find_task(TASK_SCENE))->selection.sequence;
            data = district_cell_areas[group](stage_initial_cell());
            start_area_loading(group);
            load_area_textures(find_task(TASK_SCENE), data);
            ending->step = CREDITS_LOAD_SKATER;
        }
        break;
    case CREDITS_LOAD_SKATER:
        if (!find_task(area_loader_id)) {
            int id = ((Scene *)find_task(TASK_SCENE))->selection.character;
            /* the selected character's script, &demo_player_steps[id]:
             * (id << 2) + id steps make id rows of STEPS_PER_SKATER */
            START_TRANSITION(&ending->task,
                             (unsigned char *)&demo_player_steps +
                                 ((id << 2) + (unsigned)id) *
                                     sizeof(TransitionStep));
            ending->step = CREDITS_LOAD_REPLAY;
        }
        break;
    case CREDITS_LOAD_REPLAY:
        if (!find_task(TASK_TRANSITION)) {
            CREATE_TRANSITION(&ending->task, replay.steps);
            ending->step = CREDITS_START_REPLAY;
        }
        break;
    case CREDITS_START_REPLAY:
        if (!find_task(TASK_TRANSITION)) {
            hide_loading_screen();
            scene = (Scene *)find_task(TASK_SCENE);
            create_task_with_arg(&ending->task, update_demo_replay, 0,
                                 init_demo_replay, destroy_demo_replay,
                                 sizeof(DemoReplay), TASK_DEMO_REPLAY,
                                 &scene->selection, 0);
            ending->step = CREDITS_WAIT_REPLAY;
        }
        break;
    case CREDITS_WAIT_REPLAY:
        if (!find_task(TASK_DEMO_REPLAY)) {
            ending->step = CREDITS_RELEASE;
        }
        break;
    case CREDITS_RELEASE:
        njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
        release_list_textures(TEXTURE_RELEASE_ALL);
        request_trail_clear();
        stop_area_loading();
        release_batch_textures(BATCH_STAGE);
        clear_queues();
        ending->step = CREDITS_FINISH;
        break;
    case CREDITS_FINISH:
        set_ending_state(ending, ENDING_LAST_DEMO);
        break;
    }
}
