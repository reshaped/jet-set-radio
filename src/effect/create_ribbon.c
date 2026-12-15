#include "effect/player_effects.h"
#include "effect/ribbon.h"

void create_ribbon(Task *parent, int character)
{
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0) {
        create_task_with_arg(parent, update_ribbon, draw_ribbon, init_ribbon, 0,
                             sizeof(RibbonTask), id,
                             (void *)(unsigned long)character, 0);
    }
}
