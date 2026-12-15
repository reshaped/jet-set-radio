#include "effect/skate_trail.h"
#include "effect/player_effects.h"

void create_skate_trail(Task *parent, int side)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task_with_arg(parent, update_skate_trail, draw_skate_trail,
                             init_skate_trail, 0, sizeof(SkateTrail), id,
                             (void *)(unsigned long)side, 0);
    }
}
