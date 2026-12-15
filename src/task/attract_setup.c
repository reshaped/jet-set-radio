#include "task/transition_tables.h"
#include "task/attract_readiness.h"
#include "task/stage.h"
#include "stages/group.h"

/* each district's map from a cell to its area */
AttractCheck district_cell_areas[] = {shibuya_cell_area, kogane_cell_area,
                                      benten_cell_area,  final_cell_area,
                                      bantam_cell_area,  grind_square_cell_area,
                                      extra_cell_area};

void scene_load_attract_area(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        unsigned group = scene->selection.sequence;
        int area = district_cell_areas[group](stage_initial_cell());
        start_area_loading(group);
        /* the title's archive occupies option_buffer, so each area loads
         * through a heap buffer */
        use_area_heap_buffers(1);
        if (group == STAGE_BENTEN) {
            load_area_textures(&scene->task, benten_area_zone(area));
        } else {
            load_area_textures(&scene->task, area);
        }
        scene->step = scene_load_attract_skater;
    }
}
