#include "task/factories.h"
#include "menu/records_menu.h"

Task *create_records_menu(Task *parent, int mode)
{
    return create_task(parent, update_records_menu,
                       (TaskCallback)draw_records_menu, init_records_menu,
                       destroy_records_menu, sizeof(RecordsMenu), TASK_RECORDS,
                       0);
}
