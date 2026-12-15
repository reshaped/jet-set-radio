#ifndef JGR_CAMERA_VIEW_CALL_H
#define JGR_CAMERA_VIEW_CALL_H

#include "camera/view_commands.h"
#include "task/stack.h"

/* apply_view_camera takes its first four arguments in R4 to R7, and the rest
 * on the stack. under CodeWarrior a caller pushes frame, target and rotation
 * in that order, so rotation lies at R15. apply_call returns apply_view_camera
 * typed with the first four alone, and pop_camera_arguments pops the
 * APPLY_STACK_ARGUMENTS words */
#ifdef __MWERKS__
#pragma inline_depth(8)
enum { APPLY_STACK_ARGUMENTS = 3 };
typedef void (*ApplyRegisters)(Camera *, Camera *, ViewCamera *, Vec3 *);

static inline ApplyRegisters apply_call(void)
{
    register ApplyRegisters fn;
    /* clang-format off */
    asm { MOV.L apply_view_camera, fn }
    /* clang-format on */
    return fn;
}

static inline void pop_camera_arguments(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += APPLY_STACK_ARGUMENTS;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}

/* return R15 plus offset. a local's offset from R15 grows by 4 with each
 * word pushed */
static inline void *view_local(register unsigned offset)
{
    register unsigned sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    return (void *)(sp + offset);
}
#endif

#endif
