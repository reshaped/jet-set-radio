#include "stages/grind_square/uv.h"

Task *create_stage6_uv_prop(Task *parent, TaskPlacement *placement, int flags)
{
    Stage6Object *prop =
        (Stage6Object *)create_stage6_object(parent, placement);
    /* @bug with no shared ID free, create_stage6_object returns null, and
     * the flags are written through it */
    prop->flags |= flags;
    return &prop->task;
}
