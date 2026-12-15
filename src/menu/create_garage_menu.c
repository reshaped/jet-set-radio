#include "menu/garage_menu.h"
#include "task/factories.h"

Task *create_garage_menu(Task *parent)
{
    return create_task(parent, update_garage_menu, draw_garage_menu,
                       init_garage_menu, destroy_garage_menu,
                       sizeof(GarageMenu), TASK_GARAGE, 0);
}
