#include "enemy/enemy_groups.h"
#include "enemy/fire_squad/trail.h"
#include "enemy/enemy_sound.h"
#include "system/member_offset.h"

/* CodeWarrior's arm writes these loads and stores in assembly, in the
 * registers the original uses. the other arm writes them in C */
#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma inline_depth(8)

static inline int read_started(register Task *task, register int offset)
{
    register int started;
    /* clang-format off */
    asm {
        MOV.L @(offset,task), R2
        MOV R2, started
    }
    /* clang-format on */
    return started;
}

static inline void set_word(register Task *task, register int offset,
                            register int value)
{
    /* clang-format off */
    asm {
        MOV value, R2
        MOV.L R2, @(offset,task)
    }
    /* clang-format on */
}

static inline FireSquadSource *trail_source(register Task *task,
                                            register int offset)
{
    register FireSquadSource *source;
    /* clang-format off */
    asm {
        MOV offset, R2
        MOV task, source
        ADD R2, source
    }
    /* clang-format on */
    return source;
}

typedef FireSquadTrail *(*TrailFactory)(Task *, FireSquadSource *, int);
static inline TrailFactory trail_factory(void)
{
    register TrailFactory fn;
    /* clang-format off */
    asm {
        MOV.L create_fire_squad_member_trail, R2
        MOV R2, fn
    }
    /* clang-format on */
    return fn;
}

static inline void save_trail(register Task *task, register int offset,
                              register FireSquadTrail *trail)
{
    /* clang-format off */
    asm {
        MOV offset, R0
        MOV trail, R2
        MOV.L R2, @(R0,task)
    }
    /* clang-format on */
}

static inline void set_base(register Task *task, register int offset,
                            register Motion *motion)
{
    /* clang-format off */
    asm {
        MOV offset, R6
        MOV motion, R3
        MOV R6, R0
        MOV.L R3, @(R0,task)
    }
    /* clang-format on */
}

static inline void save_sound(register Task *task, register int offset,
                              register SoundEffect *sound)
{
    /* clang-format off */
    asm {
        MOV offset, R0
        MOV sound, R2
        MOV.L R2, @(R0,task)
    }
    /* clang-format on */
}

#define SET_BASE(task, value)                                                  \
    set_base(task, MEMBER_OFFSET(EnemyMember, base), value)
#define STARTED(task) read_started(task, MEMBER_OFFSET(EnemyMember, started))
#define SET_WORD(task, field, value)                                           \
    set_word(task, MEMBER_OFFSET(EnemyMember, field), value)
#define SOURCE(task) trail_source(task, MEMBER_OFFSET(FireSquadMember, source))
#define SAVE_TRAIL(task, value)                                                \
    save_trail(task, MEMBER_OFFSET(FireSquadMember, trail), value)
#define SAVE_SOUND(task, value)                                                \
    save_sound(task, MEMBER_OFFSET(EnemyMember, sound), value)
#else
#define STARTED(task) MEMBER(task)->started
#define SET_WORD(task, field, value) (MEMBER(task)->field = (value))
#define SOURCE(task) (&FIRE_SQUAD_MEMBER(task)->source)
#define SAVE_TRAIL(task, value) (FIRE_SQUAD_MEMBER(task)->trail = (value))
#define SAVE_SOUND(task, value) (MEMBER(task)->sound = (value))
#define SET_BASE(task, value) (MEMBER(task)->base = (value))
#define trail_factory() create_fire_squad_member_trail
#endif

#include "enemy/squad/member_action_sound.h"

void fire_squad_trail_motion(Task *task)
{
    int started = STARTED(task);
    if (!started) {
        FireSquadSource *source;
        SET_WORD(task, started, started + 1);
        source = SOURCE(task);
        SET_BASE(task, MEMBER(task)->motions[FIRE_CLIP_TRAIL]);
        SAVE_TRAIL(
            task, trail_factory()(task, source, FIRE_SQUAD_MEMBER(task)->fast));
        if (!MEMBER(task)->sound) {
            SoundEffect *sound;
            PLAY_MEMBER_SOUND(task, ENEMY_CUE_ATTACK, sound);
            SAVE_SOUND(task, sound);
        }
        return;
    } else {
        advance_motion(MEMBER(task)->base, &MEMBER(task)->frame, 1,
                       MOTION_LOOP);
        if (FIRE_SQUAD_MEMBER(task)->trail->flags & TRAIL_RETRACTING) {
            SET_WORD(task, animation, FIRE_ANIM_FINISH_TRAIL);
        }
    }
}
