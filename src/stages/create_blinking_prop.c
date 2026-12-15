#include "stages/placements.h"
#include "stages/blinking_prop.h"

Task *create_blinking_prop(Task *parent, Stage3Placement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    /* @bug with no shared ID free, the original creates the task under
     * ID -1 */
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif
    return create_task_with_arg(
        parent, update_blinking_prop, (TaskCallback)draw_blinking_prop,
        (TaskInit)init_blinking_prop, destroy_blinking_prop,
        sizeof(BlinkingProp), id, placement, 0);
}
