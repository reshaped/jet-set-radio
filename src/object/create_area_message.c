#include "object/area_message.h"
#include "task/factories.h"

Task *create_area_message(Task *parent)
{
    return create_task(parent, update_area_message, draw_area_message,
                       init_area_message, destroy_area_message,
                       sizeof(AreaMessage), TASK_AREA_MESSAGE, TASK_WHEN_BUSY);
}
