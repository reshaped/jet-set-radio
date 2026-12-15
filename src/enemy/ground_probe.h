#ifndef JGR_GROUND_PROBE_H
#define JGR_GROUND_PROBE_H

#include "collision/segment_call.h"

#ifdef __MWERKS__
/* in CodeWarrior's arm, LOCAL_POINT finds start and end by their stack
 * offsets, not their names. end must be the caller's Vec3 at R15 as the
 * macro begins. start must be the one 12 bytes above it */
#define PROBE_GROUND(prop, start, end, mask)                                   \
    do {                                                                       \
        push_int_argument(mask);                                               \
        push_int_argument((prop)->task.id);                                    \
        {                                                                      \
            Hit **contacts = &(prop)->hits;                                    \
            Vec3 *to = LOCAL_POINT(end, 0);                                    \
            segment_call()((prop)->segment, LOCAL_POINT(start, 1), to,         \
                           contacts);                                          \
        }                                                                      \
        pop_segment_arguments();                                               \
    } while (0)

/* the probe of PROBE_GROUND with mask 3. its two addresses come from copies
 * of R15 in R6 and R5 */
/* clang-format off */
#define PROBE_OFFSET_GROUND(prop, start, end) \
    do { \
        register unsigned start_base, end_base; \
        push_int_argument(3); \
        push_int_argument((prop)->task.id); \
        asm { .set noreorder } \
        asm { MOV R15, R6 } \
        asm { MOV R6, end_base } \
        asm { MOV R15, R5 } \
        asm { MOV R5, start_base } \
        asm { .set reorder } \
        { \
            Vec3 *to = (Vec3 *)(end_base + 2 * sizeof(int)); \
            Hit **contacts = &(prop)->hits; \
            Vec3 *from = (Vec3 *)(start_base + 2 * sizeof(int) + sizeof(Vec3)); \
            segment_call()((prop)->segment, from, to, contacts); \
        } \
        pop_argument_pair(); \
    } while (0)
/* clang-format on */
#else
#define PROBE_GROUND(prop, start, end, mask)                                   \
    register_segment((prop)->segment, &(start), &(end), &(prop)->hits,         \
                     (prop)->task.id, mask)
#define PROBE_OFFSET_GROUND(prop, start, end) PROBE_GROUND(prop, start, end, 3)
#endif

#endif
