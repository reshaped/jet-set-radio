#ifndef JGR_STAGE_SPAWN_CALL_H
#define JGR_STAGE_SPAWN_CALL_H

#include "stages/spawn_tables.h"

/* the sound cone every spawn gets. SPAWN_SOUND_ANGLE is about 38 degrees */
#define SPAWN_SOUND_ANGLE 0x1b05
#define SPAWN_SOUND_RANGE 102.0F

#ifdef __MWERKS__
#include "task/stack.h"

/* create_stage_spawn's type cut to the arguments it takes in registers: the
 * four pointers and range. CALL_STAGE_SPAWN pushes the other
 * SPAWN_STACK_WORDS by hand, and pop_spawn_arguments drops them */
typedef Task *(*SpawnFactory)(Model *, Model *, KeyMotion *, TextureList *,
                              float);
#define SPAWN_STACK_WORDS 7

/* each loads create_stage_spawn's address. spawn_factory goes through R3,
 * and Kogane's direct_spawn_factory loads it directly */
static inline SpawnFactory spawn_factory(void)
{
    register SpawnFactory fn;
    /* clang-format off */
    asm {
        MOV.L create_stage_spawn, R3
        MOV R3, fn
    }
    /* clang-format on */
    return fn;
}

static inline SpawnFactory direct_spawn_factory(void)
{
    register SpawnFactory fn;
    /* clang-format off */
    asm { MOV.L create_stage_spawn, fn }
    /* clang-format on */
    return fn;
}

static inline void pop_spawn_arguments(void)
{
    register unsigned *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += SPAWN_STACK_WORDS;
    /* clang-format off */
    asm {
        .set noreorder
        MOV sp, R15
        .set reorder
    }
    /* clang-format on */
}

#define CALL_STAGE_SPAWN(factory, model, far_model, motion, textures, group,   \
                         body, volume, sound, pulse, event)                    \
    do {                                                                       \
        push_int_argument((int)(event));                                       \
        push_int_argument(pulse);                                              \
        push_int_argument(SPAWN_SOUND_ANGLE);                                  \
        push_int_argument(sound);                                              \
        push_int_argument((int)(volume));                                      \
        push_int_argument((int)(body));                                        \
        push_int_argument((int)(group));                                       \
        factory()(model, far_model, motion, textures, SPAWN_SOUND_RANGE);      \
        pop_spawn_arguments();                                                 \
    } while (0)

#define SPAWN_MODEL_AT(table, offset) (*(Model **)((char *)&(table) + (offset)))
#else
#define CALL_STAGE_SPAWN(factory, model, far_model, motion, textures, group,   \
                         body, volume, sound, pulse, event)                    \
    create_stage_spawn(model, far_model, motion, textures, group, body,        \
                       volume, sound, SPAWN_SOUND_ANGLE, pulse, event,         \
                       SPAWN_SOUND_RANGE)
#define SPAWN_MODEL_AT(table, offset) ((table)[(offset) / sizeof(Model *)])
#endif

/* SPAWN_MODELS scales index to the byte offset slot, which picks both
 * models. under CodeWarrior, slot is computed before CALL_STAGE_SPAWN's
 * pushes, as the original does */
#define SPAWN_MODELS(index, models, far_models, motion, textures, group, body, \
                     volume, sound, pulse, event)                              \
    do {                                                                       \
        unsigned slot = (index) * sizeof(Model *);                             \
        CALL_STAGE_SPAWN(spawn_factory, SPAWN_MODEL_AT(models, slot),          \
                         SPAWN_MODEL_AT(far_models, slot), motion,             \
                         textures[index], group[index], body[index],           \
                         volume[index], sound[index], pulse, event);           \
    } while (0)

#endif
