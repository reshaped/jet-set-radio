#include "effect/player_effects.h"

void create_wake_source(Task *parent)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task(parent, update_wake_source, 0, 0, 0, sizeof(WakeSource), id,
                    0);
    }
}
