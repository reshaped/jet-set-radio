#include "menu/garage_skaters.h"
#include "event/letterbox.h"

void draw_garage_skaters(Task *task)
{
    draw_garage_lineup(0);
}

void destroy_garage_mode_select(Task *task)
{
    Bar top, bottom;
    if (find_task(TASK_LETTERBOX)) {
        get_letterbox_bar(&top, LETTERBOX_TOP);
        get_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
        top.depth = bottom.depth = -2.0F;
        set_letterbox_bar(&top, LETTERBOX_TOP);
        set_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
    }
}
