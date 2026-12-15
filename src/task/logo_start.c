#include "task/logo_script.h"
#include "menu/logo.h"

void scene_start_logo(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        unsigned sequence;
        StagePair scripts[] = {
            {{LOAD_STAGE, STAGE_SHIBUYA}, {TRANSITION_END, 0}},
            {{LOAD_STAGE, STAGE_KOGANE}, {TRANSITION_END, 0}},
            {{LOAD_STAGE, STAGE_BENTEN}, {TRANSITION_END, 0}},
            {{LOAD_STAGE, STAGE_FINAL}, {TRANSITION_END, 0}},
            {{LOAD_STAGE, STAGE_BANTAM}, {TRANSITION_END, 0}},
#ifdef JGR_JP
            {{LOAD_STAGE, STAGE_GRIND_SQUARE}, {TRANSITION_END, 0}},
#endif
        };

        enter_scene(SCENE_LOGO);
        ++scene->selection.sequence;
        sequence = scene->selection.sequence;
        if (sequence == STAGE_FINAL) {
            scene->selection.sequence = STAGE_BANTAM;
        } else if (sequence > STAGE_BANTAM) {
            scene->selection.sequence = STAGE_SHIBUYA;
        }

        sequence = scene->selection.sequence;
        /* STAGE_BANTAM's stage loads in scene_enter_title instead */
#ifdef JGR_JP
        if (sequence < STAGE_BANTAM) {
#else
        if (sequence != STAGE_BANTAM) {
#endif
            START_ROW_TRANSITION(&scene->task, sequence, scripts);
        }
        create_task(&scene->task, update_logo, draw_logo, 0, 0,
                    sizeof(LogoTask), TASK_LOGO, 0);
        scene->step = scene_wait_logo;
    }
}
