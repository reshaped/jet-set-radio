#include "task/factories.h"
#include "menu/stage_map.h"

Task *create_stage_map_task(Task *parent)
{
    return create_task(parent, update_stage_map_task, draw_stage_map_task,
                       init_stage_map_task, destroy_stage_map_task,
                       sizeof(StageMap), TASK_STAGE_MAP, 0);
}
