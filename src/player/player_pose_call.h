#ifndef JGR_PLAYER_POSE_CALL_H
#define JGR_PLAYER_POSE_CALL_H

#include "player/player_pose.h"
#include "motion/stack.h"
#include "task/stack.h"

/* MIX_PLAYER_POSE runs bake_mix into out on the skater's model.
 * LAYER_PLAYER_POSE runs bake_layers with other at frame over pose, in place.
 * other is the fifth integer argument of each, past R4 to R7. CodeWarrior's
 * arm pushes it on the stack itself, and pops it after the call.
 * MIX_PLAYER_POSE pops it by pop, and LAYER_PLAYER_POSE by pop_argument.
 * pop_argument and pop_motion pop the same word, each in code of its own. the
 * other arm passes other as a plain argument and ignores pop */
#ifdef __MWERKS__
static inline MixRegisters player_mix_call(void)
{
    register MixRegisters fn;
    /* clang-format off */
    asm { MOV.L bake_mix, fn }
    /* clang-format on */
    return fn;
}

#define MIX_PLAYER_POSE(player, out, base, base_frame, other, other_frame,     \
                        weight, pop)                                           \
    do {                                                                       \
        push_motion(other);                                                    \
        player_mix_call()((player)->model, out, 0, base, base_frame,           \
                          other_frame, weight);                                \
        pop();                                                                 \
    } while (0)

#define LAYER_PLAYER_POSE(player, pose, other, frame)                          \
    do {                                                                       \
        push_motion(other);                                                    \
        layer_call()((player)->model, pose, 0, pose, 0, frame);                \
        pop_argument();                                                        \
    } while (0)
#else
#define MIX_PLAYER_POSE(player, out, base, base_frame, other, other_frame,     \
                        weight, pop)                                           \
    bake_mix((player)->model, out, 0, base, base_frame, other, other_frame,    \
             weight)
#define LAYER_PLAYER_POSE(player, pose, other, frame)                          \
    bake_layers((player)->model, pose, 0, pose, 0, other, frame)
#endif

#endif
