#ifndef JGR_HISTORY_HEIGHT_H
#define JGR_HISTORY_HEIGHT_H

#include "system/member_offset.h"

#ifdef __MWERKS__
/* the address of y in the Vec3 at R15. in CodeWarrior's arm,
 * POSITION_HEIGHT(v) gives it in place of &v.y. v must then be the caller's
 * Vec3 at R15 when POSITION_HEIGHT runs */
static inline float *stack_height(void)
{
    enum { height = MEMBER_OFFSET(Vec3, y) };
    register char *sp;
    register unsigned off;
    /* clang-format off */
    asm {
        MOV height, R1
        MOV R1, off
        MOV R15, sp
    }
    /* clang-format on */
    return (float *)(sp + off);
}

static inline float read_height(register float *p)
{
    register float y;
    /* clang-format off */
    asm {
        MOV p, R1
        FMOV.S @R1, y
    }
    /* clang-format on */
    return y;
}

#define POSITION_HEIGHT(v) stack_height()
#else
#define POSITION_HEIGHT(v) (&(v).y)
#define read_height(p) (*(p))
#endif

#endif
