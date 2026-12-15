#include "enemy/helicopter/helicopter.h"
#include "enemy/enemy_history_effect.h"
#include "object/route_guide.h"

/* create_enemy_beam_effect takes result, its fifth argument, on the stack.
 * CodeWarrior's arms push it before the other four are computed, as the
 * original does */
static inline void fire_at_player(Helicopter *v, EnemyTask *enemy, int mode)
{
    unsigned index = enemy_history_index;
#ifdef __MWERKS__
    push_result(0);
    effect_call()(&v->origin, BEAM_SAMPLE(index), mode, enemy->type);
    pop_result();
#else
    create_enemy_beam_effect(&v->origin, &enemy_player_history[index], mode,
                             enemy->type, 0);
#endif
}

static inline void probe_line_of_fire(Helicopter *v, EnemyTask *enemy)
{
    unsigned index = enemy_history_index;
#ifdef __MWERKS__
    push_result(&v->blocked);
    effect_call()(&v->origin, BEAM_SAMPLE(index), BEAM_PROBE, enemy->type);
    pop_argument();
#else
    create_enemy_beam_effect(&v->origin, &enemy_player_history[index],
                             BEAM_PROBE, enemy->type, &v->blocked);
#endif
}

void helicopter_fire(Helicopter *v)
{
    Player *player;

    enemy_marker_requested = 1;
    if (route_guide_active) {
        if (v->extra_sound) {
            delete_task(&v->extra_sound->task);
            v->extra_sound = 0;
        }
        v->interval = v->timing->interval;
        v->detail_action = HELICOPTER_DETAIL_WAIT;
    } else if (--v->interval <= 0) {
        EnemyTask *enemy = v->enemy;
        if (enemy->flags & ENEMY_AIM_PENDING) {
            fire_at_player(v, enemy, BEAM_HIT);
        } else {
            fire_at_player(v, enemy, BEAM_GROUND);
        }
        if (--v->count <= 0) {
            if (v->extra_sound) {
                delete_task(&v->extra_sound->task);
                v->extra_sound = 0;
            }
            v->interval = v->timing->interval;
            v->detail_action = HELICOPTER_DETAIL_WAIT;
        } else {
            v->interval = v->timing->repeat_ticks;
        }
    } else if ((unsigned)v->interval <= v->timing->warning_ticks) {
        EnemyTask *enemy = v->enemy;
        if (!(enemy->flags & ENEMY_AIM_STARTED)) {
            probe_line_of_fire(v, enemy);
            v->enemy->flags |= (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
        } else if (v->enemy->flags & ENEMY_AIM_PENDING) {
            player = (Player *)find_task(TASK_PLAYER);
            if (v->blocked || !enemy_can_target_player() ||
                (player->state == PLAYER_STATE_SKATE && player->boost_timer)) {
                v->enemy->flags &= ~ENEMY_AIM_PENDING;
            } else {
                enemy_marker_animation_requested = 1;
            }
        }
    }
    if (v->detail &&
        advance_motion(v->detail, &v->detail_frame, 1, MOTION_CLAMP)) {
        v->detail = 0;
    }
}
