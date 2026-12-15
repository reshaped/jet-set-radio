#include "player/player_reflection.h"
#include "effect/player_effects.h"

void create_player_reflection(Task *parent)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task(parent, update_player_reflection, draw_player_reflection,
                    init_player_reflection, destroy_player_reflection,
                    sizeof(Reflection), id, 0);
    }
}
