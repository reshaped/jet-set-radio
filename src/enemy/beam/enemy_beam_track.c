#include "timing.h"
#include "enemy/beam/beam.h"
#include "enemy/enemy_history_effect.h"

#define PLAYER(task) (BEAM(task)->owner->player)

void beam_track(Task *task)
{
    EnemyTask *owner; /* loaded in the lock's test, and read after it */
    unsigned delay = PLAYER(task)->speed * enemy_beam_settings.history_scale;
    enemy_marker_requested = 1;
    if (delay >= PLAYER_HISTORY) {
        BEAM(task)->history_index = enemy_history_index + 1;
        if (BEAM(task)->history_index >= PLAYER_HISTORY) {
            BEAM(task)->history_index = 0;
        }
    } else {
        BEAM(task)->history_index = enemy_history_index - delay;
        if (BEAM(task)->history_index < 0) {
            BEAM(task)->history_index += PLAYER_HISTORY;
        }
    }

    if (!poll_enemy_trigger(BEAM(task)->owner)) {
        BEAM(task)->state = SNIPER_CHECK_PATH;
        BEAM(task)->owner->timer = 0;
    } else if (beam_player_ahead_in_range(task)) {
        BEAM(task)->state = SNIPER_AIM_RETREAT;
        BEAM(task)->animation = SNIPER_ANIM_BEGIN_RETREAT;
    } else if ((int)--BEAM(task)->owner->timer <= 0) {
        BEAM(task)->state = SNIPER_FIRE;
        BEAM(task)->owner->timer = enemy_beam_settings.cooldown;
    } else if ((owner = BEAM(task)->owner)->timer <=
                   enemy_beam_settings.lock_ticks &&
               !(owner->flags & SNIPER_AIM_STARTED)) {
        /* a copy of enemy_history_index, which BEAM_SAMPLE reads twice */
        unsigned index;
        owner->flags |= (SNIPER_AIM_STARTED | SNIPER_LOCKED);
        index = enemy_history_index;
        /* both arms make one call. CodeWarrior's arm pushes result, the one
         * argument passed on the stack, by hand. it reaches origin and the
         * owner's type through effect_origin and history_owner */
#ifdef __MWERKS__
        push_result(&BEAM(task)->blocked);
        effect_call()(effect_origin(task), BEAM_SAMPLE(index), BEAM_PROBE,
                      history_owner(&BEAM(task)->owner)->type);
        pop_result();
#else
        create_enemy_beam_effect(&BEAM(task)->origin, BEAM_SAMPLE(index),
                                 BEAM_PROBE, BEAM(task)->owner->type,
                                 &BEAM(task)->blocked);
#endif
    } else if (owner->flags & SNIPER_LOCKED) {
        if (BEAM(task)->blocked ||
            (owner->player->state == PLAYER_STATE_SKATE &&
             owner->player->boost_timer) ||
            !enemy_can_target_player()) {
            BEAM(task)->owner->flags &= ~SNIPER_LOCKED;
        } else {
            enemy_marker_animation_requested = 1;
        }
    }

    if (BEAM(task)->beam_hits) {
        BEAM(task)->owner->flags |= SNIPER_HIT;
    } else {
        BEAM(task)->owner->flags &= ~SNIPER_HIT;
    }
    aim_beam_task(task);
}
