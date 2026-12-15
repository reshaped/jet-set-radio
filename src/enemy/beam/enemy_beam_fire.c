#include "timing.h"
#include "enemy/beam/beam.h"
#include "enemy/enemy_history_effect.h"

/* both arms make one call. CodeWarrior's arm pushes the null result, the
 * one argument passed on the stack, by hand. it spells
 * &enemy_player_history[index] as an offset of 3 * index floats. its empty
 * .set noreorder and .set reorder pair sits between the offset and the call */
static inline void beam_effect(Task *task, unsigned index, int mode)
{
#ifdef __MWERKS__
    register unsigned offset;
    push_result(0);
    offset = ((int)index << 1) + index;
    /* clang-format off */
    asm { .set noreorder }
    asm { .set reorder } /* clang-format on */
    effect_call()(
        effect_origin(task),
        (Vec3 *)((char *)enemy_player_history + offset * sizeof(float)), mode,
        history_owner(&BEAM(task)->owner)->type);
    pop_result();
#else
    create_enemy_beam_effect(&BEAM(task)->origin, BEAM_SAMPLE(index), mode,
                             BEAM(task)->owner->type, 0);
#endif
}

void beam_fire(Task *task)
{
    BEAM(task)->state = SNIPER_WAIT_FOR_RESET;
    BEAM(task)->animation = SNIPER_ANIM_FIRE;
    if (++BEAM(task)->history_index >= PLAYER_HISTORY) {
        BEAM(task)->history_index = 0;
    }
    if (BEAM(task)->owner->flags & SNIPER_LOCKED) {
        enemy_marker_animation_requested = 1;
        beam_effect(task, enemy_history_index, BEAM_HIT);
    } else {
        enemy_marker_requested = 1;
        beam_effect(task, BEAM(task)->history_index, BEAM_GROUND);
    }
    BEAM(task)->owner->flags &= ~(SNIPER_AIM_STARTED | SNIPER_LOCKED);
}
