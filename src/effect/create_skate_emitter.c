#include "effect/player_effects.h"

void create_skate_emitter(Task *parent, int side)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task_with_arg(parent, update_skate_emitter, 0,
                             init_skate_emitter, 0, sizeof(SkateEmitter), id,
                             (void *)(unsigned long)side, 0);
    }
}
