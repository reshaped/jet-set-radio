#include "enemy/final/stagelast_set00.h"
#include "motion/stack.h"

#ifdef __MWERKS__
#pragma inline_depth(8)

static inline unsigned char read_state(register unsigned char *field)
{
    register int raw;
    register unsigned char value;
    /* clang-format off */
    asm {
        MOV.B @field, raw
        MOV raw, R3
        EXTU.B R3, R3
        MOV R3, value
    }
    /* clang-format on */
    return value;
}
#else
#define read_state(field) (*(field))
#endif

void animate_set00(Set00Task *actor)
{
    float weight;
    unsigned char state = read_state(&actor->state);

    if (state != (actor->previous & 255)) {
        actor->previous = state;
        actor->reserved_after_state = 0;
        actor->motion = stagelast_set17_motions[actor->state & 255];
        actor->frame = 0;
        actor->weight = 0;
        copy_motion_frame(stagelast_set17_model, actor->from, 0, actor->current,
                          0);
    }

    if (actor->weight < 1.0F) {
        actor->weight += 0.2F;
        weight = actor->weight;
        if (weight > 1.0F) {
            copy_motion_frame(stagelast_set17_model, actor->current, 0,
                              actor->motion, actor->frame);
        } else {
#ifdef __MWERKS__
            push_motion(actor->motion);
            ((MixRegisters)bake_mix)(stagelast_set17_model, actor->current, 0,
                                     actor->from, 0, actor->frame, weight);
            pop_motion();
#else
            bake_mix(stagelast_set17_model, actor->current, 0, actor->from, 0,
                     actor->motion, actor->frame, weight);
#endif
        }
    } else {
        copy_motion_frame(stagelast_set17_model, actor->current, 0,
                          actor->motion, actor->frame);
        if (advance_motion(actor->motion, &actor->frame, 1, MOTION_CLAMP)) {
            stagelast_set00_steps[actor->state & 255](actor);
        }
    }
}
