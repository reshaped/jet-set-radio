#include "effect/player_effects.h"

void create_player_trails(Task *parent, int character)
{
    if (!(((Player *)parent)->flags & PLAYER_SECONDARY)) {
        int id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                                   TASK_PLAYER_EFFECT_LAST);
        if (id >= 0) {
            create_task_with_arg(parent, update_player_trails,
                                 draw_player_trails, init_player_trails,
                                 destroy_player_trails, sizeof(PlayerTrails),
                                 id, (void *)(unsigned long)character, 0);
        }
    }
}
