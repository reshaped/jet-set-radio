#ifndef JGR_PARTNER_MODELS_H
#define JGR_PARTNER_MODELS_H

#include "menu/player_selection.h"

#ifdef __MWERKS__
#pragma inline_depth(8)

/* select_player_models takes five arguments. the SH-4 passes the first
 * four in R4 to R7. the fifth, the texture slot, goes on the stack.
 * ModelRegisters is its type without the fifth, so a call through it loads
 * R4 to R7 alone. push_texture pushes the slot before that call, and the
 * caller drops it after */
typedef void (*ModelRegisters)(int, int, Model **, Model **);

static inline void push_texture(register TextureList **texture)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L texture, @-R15
        .set reorder
    }
    /* clang-format on */
}

static inline ModelRegisters model_selector(void)
{
    register ModelRegisters fn;
    /* clang-format off */
    asm { MOV.L select_player_models, fn }
    /* clang-format on */
    return fn;
}
#endif

#endif
