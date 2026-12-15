#include "stages/placements.h"
#include "stages/prop_callbacks.h"
#include "stages/benten/district.h"

Task *create_stage3_billboard(Task *parent, Stage3Placement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    /* @bug with no shared ID free, the original creates the task under
     * ID -1 */
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif
    return create_task_with_arg(parent, update_stage3_billboard,
                                draw_stage3_billboard, init_stage3_billboard,
                                destroy_stage3_billboard,
                                sizeof(Stage3Billboard), id, placement, 0);
}
