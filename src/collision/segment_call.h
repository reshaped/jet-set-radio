#ifndef JGR_SEGMENT_CALL_H
#define JGR_SEGMENT_CALL_H

#include "collision/query.h"
#include "task/stack.h"

/* register_segment takes its first four arguments in R4 to R7, and id and
 * mask on the stack. under CodeWarrior a caller pushes mask, then id, so id
 * lies at R15. segment_call returns register_segment typed with the first
 * four alone. pop_argument_pair or pop_segment_arguments then pops the
 * SEGMENT_STACK_ARGUMENTS words */
#ifdef __MWERKS__
#pragma inline_depth(8)
enum { SEGMENT_STACK_ARGUMENTS = 2 };

typedef void (*SegmentRegisters)(Segment *, Vec3 *, Vec3 *, Hit **);

static inline SegmentRegisters segment_call(void)
{
    register SegmentRegisters fn;
    /* clang-format off */
    asm { MOV.L register_segment, fn }
    /* clang-format on */
    return fn;
}

/* return R15 plus offset. LOCAL_POINT ignores point and returns the Vec3
 * that lies slot Vec3s above the pushed words. the caller picks the slot
 * where the frame keeps point */
static inline Vec3 *segment_local(register unsigned offset)
{
    register unsigned sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    return (Vec3 *)(sp + offset);
}

#define LOCAL_POINT(point, slot)                                               \
    segment_local(SEGMENT_STACK_ARGUMENTS * sizeof(int) + (slot) * sizeof(Vec3))

#define REGISTER_LOCAL_SEGMENT(segment, start, end, hits, id, mask)            \
    do {                                                                       \
        push_int_argument(mask);                                               \
        push_int_argument(id);                                                 \
        {                                                                      \
            Vec3 *endpoint = (end);                                            \
            segment_call()(segment, start, endpoint, hits);                    \
        }                                                                      \
        pop_argument_pair();                                                   \
    } while (0)

/* pop the two words as pop_argument_pair does, without .set noreorder. the
 * scheduler may thus move the write to R15 */
static inline void pop_segment_arguments(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += SEGMENT_STACK_ARGUMENTS;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}

#define SEGMENT_WITH_POP(restore, segment, start, end, hits, id, mask)         \
    do {                                                                       \
        push_int_argument(mask);                                               \
        push_int_argument(id);                                                 \
        segment_call()(segment, start, end, hits);                             \
        restore();                                                             \
    } while (0)
#else
#define REGISTER_LOCAL_SEGMENT REGISTER_SEGMENT
#define LOCAL_POINT(point, slot) (&(point))
#define SEGMENT_WITH_POP(restore, segment, start, end, hits, id, mask)         \
    register_segment(segment, start, end, hits, id, mask)
#endif

#define REGISTER_SEGMENT(segment, start, end, hits, id, mask)                  \
    SEGMENT_WITH_POP(pop_argument_pair, segment, start, end, hits, id, mask)

#endif
