#include "menu/garage_menu.h"
#include "task/factories.h"

Task *create_garage_music(Task *parent)
{
    return create_task(parent, update_garage_music, draw_garage_music,
                       init_garage_music, destroy_garage_music,
                       sizeof(MusicMenu), TASK_GARAGE_MUSIC, 0);
}
