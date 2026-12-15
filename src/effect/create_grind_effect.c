#include "effect/player_effects.h"

void create_grind_effect(Task *parent, int side)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task_with_arg(parent, update_grind_effect, draw_grind_effect,
                             init_grind_effect, 0, sizeof(GrindEffect), id,
                             (void *)(unsigned long)side, 0);
    }
}
