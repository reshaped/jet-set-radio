#include "effect/player_effects.h"

void create_skate_streak(Task *parent, int point)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task_with_arg(parent, update_skate_streak, draw_skate_streak,
                             init_skate_streak, 0, sizeof(SkateStreak), id,
                             (void *)(unsigned long)point, 0);
    }
}
