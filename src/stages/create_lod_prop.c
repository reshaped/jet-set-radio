#include "stages/lod_prop.h"
#include "stages/placements.h"
#include "stages/prop_callbacks.h"

Task *create_flagged_lod_prop(Task *parent, TaskPlacement *placement, int flags)
{
    LodProp *prop = (LodProp *)create_lod_prop(parent, placement);
    /* @bug with no shared ID free, create_lod_prop returns null, and the
     * flags are written through it */
#ifdef NONMATCHING
    if (!prop) {
        return 0;
    }
#endif
    prop->flags |= flags;
    return &prop->task;
}

Task *create_lod_prop(Task *parent, TaskPlacement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id < 0) {
        return 0;
    }
    return create_task_with_arg(parent, update_lod_prop, draw_lod_prop_task,
                                init_lod_prop, destroy_lod_prop,
                                sizeof(LodProp), id, placement, TASK_WHEN_BUSY);
}
