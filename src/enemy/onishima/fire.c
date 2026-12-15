#include "object/route_guide.h"
#include "enemy/onishima/onishima.h"
#include "enemy/squad/member_history_effect.h"
#include "enemy/history_height.h"

/* the heights above owner->position that the probe and the shots start
 * from */
#define PROBE_HEIGHT 10.0F
#define SHOT_HEIGHT 7.0F

/* the burst's first GROUND_SHOTS shots are always BEAM_GROUND, and
 * EMPTY_SHOTS empty ones follow its last */
#define GROUND_SHOTS 2
#define EMPTY_SHOTS 3

#ifdef __MWERKS__
#pragma opt_common_subs off

/* sample_index's twin. sample_index loads the history index through R3,
 * and this loads it through R4 */
static inline unsigned read_history_index(register unsigned *slot)
{
    register unsigned index;
    /* clang-format off */
    asm {
        MOV.L @slot, R4
        MOV R4, index
    }
    /* clang-format on */
    return index;
}

/* push_result's twin, which moves result through R0 before it pushes it */
static inline void push_effect_result(register int *result)
{
    /* clang-format off */
    asm {
        MOV result, R0
        .set noreorder
        MOV.L R0, @-R15
        .set reorder
    }
    /* clang-format on */
}

/* AIM_AT_SAMPLE at offset 0, pushing result with push_effect_result */
#define AIM_EFFECT(origin, index, owner, result)                               \
    do {                                                                       \
        unsigned component;                                                    \
        push_effect_result(result);                                            \
        component = ((int)(index) << 1) + (index);                             \
        effect_call()(                                                         \
            stack_origin(0),                                                   \
            (Vec3 *)((char *)history_base() + component * sizeof(float)), 2,   \
            history_owner(&(owner))->type);                                    \
        pop_argument();                                                        \
    } while (0)

/* FIRE_AT_SAMPLE in BEAM_GROUND mode at offset 0. it pops with pop_result,
 * where FIRE_AT_SAMPLE pops with pop_argument */
#define FIRE_GROUND_BEAM(origin, owner)                                        \
    do {                                                                       \
        unsigned index = enemy_history_index;                                  \
        push_result(0);                                                        \
        effect_call()(stack_origin(0), BEAM_SAMPLE(index), BEAM_GROUND,        \
                      (owner)->type);                                          \
        pop_result();                                                          \
    } while (0)
#else
#define read_history_index sample_index
#define AIM_EFFECT(origin, index, owner, result)                               \
    AIM_AT_SAMPLE(origin, 0, index, owner, result)
#define FIRE_GROUND_BEAM(origin, owner)                                        \
    FIRE_AT_SAMPLE(origin, 0, BEAM_GROUND, owner)
#endif
#define FIRE_HIT_BEAM(origin, owner) FIRE_AT_SAMPLE(origin, 0, BEAM_HIT, owner)

void onishima_fire(Task *task)
{
    Onishima *e = ONISHIMA(task);
    Vec3 origin = e->owner->position;
    int sound;

    enemy_marker_requested = 1;
    if (!(e->owner->flags & ENEMY_ATTACK_REQUEST)) {
        e->state = ONISHIMA_FINISH_EFFECT;
        e->owner->timer = 0;
        return;
    }
    e->owner->flags |= ONISHIMA_ATTACK_ACTIVE;
    accelerate_onishima(task, e->movement->max_speed);
    if (move_onishima_to_target(task) > e->movement->distance ||
        e->owner->player->state == PLAYER_STATE_KNOCKDOWN ||
        player_region < 0) {
        e->state = ONISHIMA_FINISH_EFFECT;
        e->owner->timer = 0;
        return;
    }
    report_enemy_distance(e->owner->type, e->owner->count, e->owner->distance);
    check_onishima_hits(task);
    if ((int)e->owner->timer-- > 0) {
        if (e->owner->timer <= onishima_timing.warning_ticks &&
            (unsigned)e->repeats <=
                onishima_timing.repeat_count - GROUND_SHOTS) {
            if (!(e->owner->flags & ENEMY_AIM_STARTED)) {
                unsigned index;
                float *height = POSITION_HEIGHT(origin);
                index = read_history_index(&enemy_history_index);
                origin.y = read_height(height) + PROBE_HEIGHT;
                AIM_EFFECT(origin, index, e->owner, &e->aim_blocked);
                e->owner->flags |= (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
            } else if (e->owner->flags & ENEMY_AIM_PENDING) {
                Player *player = (Player *)find_task(TASK_PLAYER);
#ifdef NONMATCHING
                if (!player) {
                    e->owner->flags &= ~ENEMY_AIM_PENDING;
                    return;
                }
#endif
                if (e->aim_blocked ||
                    (player->state == PLAYER_STATE_SKATE &&
                     player->boost_timer) ||
                    !enemy_can_target_player()) {
                    e->owner->flags &= ~ENEMY_AIM_PENDING;
                } else {
                    enemy_marker_animation_requested = 1;
                }
                return;
            }
        }
    } else {
        e->animation = ONISHIMA_ANIM_FIRE;
        origin.y += SHOT_HEIGHT;
        if (e->repeats > 0) {
            EnemyTask *owner = e->owner;
            if (!(owner->flags & ENEMY_AIM_PENDING) ||
                (unsigned)e->repeats >
                    onishima_timing.repeat_count - GROUND_SHOTS) {
                FIRE_GROUND_BEAM(origin, owner);
            } else {
                FIRE_HIT_BEAM(origin, owner);
            }
            e->owner->flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
            e->started = 0;
            sound = ONISHIMA_SFX_FIRE;
        } else {
            sound = ONISHIMA_SFX_EMPTY;
        }
        if (e->sounds[ONISHIMA_SOUND_FIRE]) {
            delete_task(&e->sounds[ONISHIMA_SOUND_FIRE]->task);
        }
        e->sounds[ONISHIMA_SOUND_FIRE] =
            play_enemy_sound(task, &e->owner->position, sound);
        if (--e->repeats <= -EMPTY_SHOTS) {
            e->state = ONISHIMA_FINISH_EFFECT;
            e->owner->timer = 0;
        } else if ((unsigned)e->repeats ==
                   onishima_timing.repeat_count - GROUND_SHOTS) {
            e->owner->timer = onishima_timing.repeat_ticks;
        } else {
            e->owner->timer = onishima_timing.interval;
        }
    }
}
