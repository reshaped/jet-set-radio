#include "stages/placements.h"
#include "stages/prop_callbacks.h"
#include "stages/grind_square/uv.h"

Task *create_stage6_object(Task *parent, TaskPlacement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id < 0) {
        return 0;
    }
    /* TASK_WHEN_BUSY runs the prop's update and draw while the task queue is
     * busy. its UV animation keeps moving through camera events */
    return create_task_with_arg(parent, update_stage6_object,
                                draw_stage6_object, init_stage6_object,
                                destroy_stage6_object, sizeof(Stage6Object), id,
                                placement, TASK_WHEN_BUSY);
}
