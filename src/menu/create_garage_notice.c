#include "menu/garage_menu.h"
#include "task/factories.h"

Task *create_garage_notice(Task *parent)
{
    return create_task(parent, update_garage_notice, draw_garage_notice,
                       init_garage_notice, destroy_garage_notice,
                       sizeof(GarageNotice), TASK_GARAGE_NOTICE, 0);
}
