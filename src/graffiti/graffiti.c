/* a notice shows one graffiti's number beside the spray meter. every notice
 * counts toward the stage's results, whether or not a meter shows it */
#include "save/settings.h"
#include "graffiti/graffiti.h"

/* a notice's color, yellow */
#define NOTICE_COLOR 0xffffff00

int graffiti_count;

static inline void notify_graffiti(int id)
{
    GraffitiMeter *meter = (GraffitiMeter *)find_task(TASK_GRAFFITI_METER);
    if (meter) {
        meter->notice_timer = -GRAFFITI_NOTICE_TICKS;
        meter->notice_id = id;
        meter->notice_color = NOTICE_COLOR;
    }
    ++graffiti_count;
}

void set_graffiti_flag(int id, int value)
{
    game_settings.graffiti[id] = value;
    notify_graffiti(id);
}

void show_graffiti(int id, int value)
{
    (void)value;
    notify_graffiti(id);
}

void destroy_graffiti_meter(Task *task)
{
}
