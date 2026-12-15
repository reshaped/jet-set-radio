#ifndef JET_INTERRUPT_H
#define JET_INTERRUPT_H

#ifdef NONMATCHING
#include <machine.h>
#else
/* the level that masks every interrupt. as a mask, it keeps the four bits of a
 * level that SR's mask field holds */
enum { IMASK_ALL = 15 };
/* SR's interrupt mask field, bits 4 to 7 */
#define SR_IMASK 0xf0U
#define IMASK_SHIFT 4

/* set_imask as machine.h declares it, for CodeWarrior */
static inline void set_imask(int level)
{
    register unsigned status = 0;
    /* clang-format off */
    asm { stc SR, status };
    /* clang-format on */
    status = (status & ~SR_IMASK) | ((level & IMASK_ALL) << IMASK_SHIFT);
    /* clang-format off */
    asm { ldc status, SR };
    /* clang-format on */
}
#endif

#endif
