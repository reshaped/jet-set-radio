/* id is a shared task ID that the caller reserved. destroy_flying_prop
 * releases it */
#include "stages/placements.h"
#include "stages/flying_prop.h"

Task *create_flying_prop(Task *parent, int id, Stage3Placement *placement)
{
    return create_task_with_arg(parent, update_flying_prop,
                                (TaskCallback)draw_flying_prop,
                                (TaskInit)init_flying_prop, destroy_flying_prop,
                                sizeof(FlyingProp), id, placement, 0);
}
