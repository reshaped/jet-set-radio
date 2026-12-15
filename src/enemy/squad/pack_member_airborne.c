#include "enemy/enemy_movement.h"
#include "system/member_offset.h"
#include "enemy/squad/pack.h"
#include "enemy/enemy_sound.h"

/* CodeWarrior's arm writes the member's fields and tests its flags in asm,
 * for the original's bytes. the port's arm spells each in C */
#ifdef __MWERKS__
static inline void store_member_word(register Task *task, register int offset,
                                     register int value)
{
    /* clang-format off */
    asm {
        MOV value, R2
        MOV.L R2, @(offset,task)
    }
    /* clang-format on */
}

static inline void save_sound(register Task *task, register int offset,
                              register SoundEffect *value)
{
    /* clang-format off */
    asm {
        MOV offset, R0
        MOV value, R2
        MOV.L R2, @(R0,task)
    }
    /* clang-format on */
}

static inline unsigned member_flag(register unsigned flags, register int mask)
{
    register unsigned result;
    /* clang-format off */
    asm {
        MOV flags, R2
        AND mask, R2
        MOV R2, result
    }
    /* clang-format on */
    return result;
}

static inline void stop_member(register Task *base, register int offset,
                               register float speed)
{
    register float *dst;
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV base, dst
        ADD R2, dst
    }
    /* clang-format on */
    *dst = speed;
}

#define MEMBER_SET(t, field, value)                                            \
    store_member_word(t, MEMBER_OFFSET(EnemyMember, field), value)
#define MEMBER_SOUND(t, effect)                                                \
    save_sound(t, MEMBER_OFFSET(EnemyMember, sound), effect)
#define MEMBER_STOP(t)                                                         \
    stop_member(t, MEMBER_OFFSET(EnemyMember, point.speed), 0.0F)
#pragma push
#pragma opt_common_subs off
#pragma inline_depth(8)

#else
#define MEMBER_SET(t, field, value) (MEMBER(t)->field = (value))
#define MEMBER_SOUND(t, effect) (MEMBER(t)->sound = (effect))
#define MEMBER_STOP(t) (MEMBER(t)->point.speed = 0.0F)
#define member_flag(flags, mask) ((flags) & (mask))
#endif

#include "enemy/squad/member_action_sound.h"

void pack_member_airborne(Task *task)
{
    check_member_contact(task);
    move_airborne_member(task);
    if ((MEMBER(task)->point.flags & ENEMY_PLAYER_CONTACT) &&
        try_member_grab(task, 0)) {
        return;
    }
    if (!member_flag(MEMBER(task)->point.flags, ENEMY_AIRBORNE)) {
        register int tilt = 0;
        MEMBER_SET(task, state, DOG_BEGIN_JUMP);
        MEMBER_SET(task, point.rotation.x, tilt);
        MEMBER_SET(task, animation, DOG_ANIM_TAKEOFF);
        MEMBER_STOP(task);
        if (!MEMBER(task)->sound) {
            SoundEffect *sound;
            PLAY_MEMBER_SOUND(task, ENEMY_CUE_ATTACK, sound);
            MEMBER_SOUND(task, sound);
        }
    }
}

#ifdef __MWERKS__
#pragma pop
#endif
