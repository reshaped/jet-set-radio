#include "stages/placements.h"
#include "stages/prop_callbacks.h"
#include "stages/benten/district.h"

Task *create_stage3_uv_prop(Task *parent, Stage3Placement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id < 0) {
        return 0;
    }
    return create_task_with_arg(parent, update_stage3_uv_prop,
                                draw_stage3_uv_prop, init_stage3_uv_prop,
                                destroy_stage3_uv_prop, sizeof(Stage3UvProp),
                                id, placement, TASK_WHEN_BUSY);
}
