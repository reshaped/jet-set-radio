#include "effect/player_effects.h"

void create_point_spray(Task *parent, int point)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task_with_arg(parent, update_point_spray, draw_point_spray,
                             init_point_spray, 0, sizeof(PointSpray), id,
                             (void *)(unsigned long)point, 0);
    }
}
