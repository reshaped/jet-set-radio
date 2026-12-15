#ifndef JGR_TASK_STACK_H
#define JGR_TASK_STACK_H

#ifdef __MWERKS__
/* push a call's stack arguments by hand, and pop them after the call.
 * CodeWarrior doesn't know that these move SP. until the pop, a local's
 * address comes out a word low for each word pushed */
static inline void pop_argument(void)
{
    register unsigned *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    ++sp;
    /* clang-format off */
    asm {
        .set noreorder
        MOV sp, R15
        .set reorder
    }
    /* clang-format on */
}

static inline void push_int_argument(register int argument)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L argument, @-R15
        .set reorder
    }
    /* clang-format on */
}

static inline void pop_argument_pair(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += 2;
    /* clang-format off */
    asm {
        .set noreorder
        MOV sp, R15
        .set reorder
    }
    /* clang-format on */
}
#endif

#endif
