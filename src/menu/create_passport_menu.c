#include "menu/garage_menu.h"
#include "task/factories.h"

Task *create_passport_menu(Task *parent)
{
    return create_task(parent, update_passport_menu, draw_passport_menu,
                       init_passport_menu, destroy_passport_menu,
                       sizeof(PassportMenu), TASK_PASSPORT, 0);
}
