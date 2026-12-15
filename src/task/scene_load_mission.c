#include "task/transition_call.h"
#include "task/stage.h"

void scene_load_mission(Scene *scene)
{
    enter_scene(SCENE_STAGE);
    prepare_transition(TEXTURE_ALL);
    START_TRANSITION(&scene->task, stage_groups[scene->selection.stage_group]
                                               [scene->selection.stage_index]);
    show_loading_screen();
    scene->step = scene_load_mission_set;
}
