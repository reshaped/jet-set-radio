#include "archives/requests.h"
#include "task/stage.h"

void scene_load_stage(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        TransitionStep shibuya[] = {{LOAD_STAGE, STAGE_SHIBUYA},
                                    {LOAD_SOUND, 61},
                                    {LOAD_SOUND, 67},
                                    {TRANSITION_END, 0}};
        TransitionStep kogane[] = {{LOAD_STAGE, STAGE_KOGANE},
                                   {LOAD_SOUND, 60},
                                   {LOAD_SOUND, 65},
                                   {TRANSITION_END, 0}};
        TransitionStep benten[] = {{LOAD_STAGE, STAGE_BENTEN},
                                   {LOAD_SOUND, 59},
                                   {LOAD_SOUND, 64},
                                   {TRANSITION_END, 0}};
        TransitionStep final_stage[] = {
            {LOAD_STAGE, STAGE_FINAL}, {LOAD_SOUND, 66}, {TRANSITION_END, 0}};
        TransitionStep bantam[] = {{LOAD_STAGE, STAGE_BANTAM},
                                   {LOAD_SOUND, 73},
                                   {LOAD_SOUND, 75},
                                   {TRANSITION_END, 0}};
        TransitionStep grind_square[] = {{LOAD_STAGE, STAGE_GRIND_SQUARE},
                                         {LOAD_SOUND, 74},
                                         {LOAD_SOUND, 76},
                                         {TRANSITION_END, 0}};
        TransitionStep extra[] = {
            {LOAD_STAGE, STAGE_EXTRA}, {LOAD_SOUND, 66}, {TRANSITION_END, 0}};
        TransitionStep training[] = {{LOAD_STAGE, STAGE_SHIBUYA},
                                     {LOAD_TUTORIAL, 0},
                                     {LOAD_SOUND, 61},
                                     {LOAD_SOUND, 67},
                                     {TRANSITION_END, 0}};

        scene->selection.stage_group = stage_group();
        switch (scene->selection.stage_group) {
        case STAGE_KOGANE:
            scene->script = kogane;
            break;
        case STAGE_BENTEN:
            scene->script = benten;
            break;
        case STAGE_FINAL:
            scene->script = final_stage;
            break;
        case STAGE_BANTAM:
            scene->script = bantam;
            break;
        case STAGE_GRIND_SQUARE:
            scene->script = grind_square;
            break;
        case STAGE_EXTRA:
            scene->script = extra;
            break;
        default:
            if (scene->selection.stage_index == SHIBUYA_TUTORIAL) {
                scene->script = training;
            } else {
                scene->script = shibuya;
                scene->selection.stage_group = STAGE_SHIBUYA;
            }
            break;
        }
        CREATE_TRANSITION(&scene->task, scene->script);
        scene->step = scene_load_skater;
    }
}
