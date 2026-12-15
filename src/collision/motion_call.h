#ifndef JGR_MOTION_CALL_H
#define JGR_MOTION_CALL_H

#include "task/stack.h"
#include "collision/body_model.h"
#include "system/member_offset.h"

/* the registrations these call take frame in FR4 and points on the stack.
 * their other arguments go in R4 to R7. under CodeWarrior, REGISTER_MOTION
 * pushes a null points first. a _call function loads the registration's
 * address, typed without points. REGISTER_MOTION calls through it, then pops
 * the word */
#ifdef __MWERKS__
#pragma inline_depth(8)

static inline void push_points(register Vec3 *points)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L points, @-R15
        .set reorder
    }
    /* clang-format on */
}

typedef void (*BodyRegisters)(CollisionBody *, Motion *, float, Hit **, int);
typedef void (*CollisionRegisters)(CollisionGroup *, Motion *, float, Hit **,
                                   int);

static inline BodyRegisters body_call(void)
{
    register BodyRegisters fn;
    /* clang-format off */
    asm { MOV.L register_body_motion, fn }
    /* clang-format on */
    return fn;
}

static inline CollisionRegisters collision_call(void)
{
    register CollisionRegisters fn;
    /* clang-format off */
    asm { MOV.L register_collision_motion, fn }
    /* clang-format on */
    return fn;
}

typedef void (*BodyTrackRegisters)(CollisionBody *, KeyMotion *, float, Hit **,
                                   int);

static inline BodyTrackRegisters body_track_call(void)
{
    register BodyTrackRegisters fn;
    /* clang-format off */
    asm { MOV.L register_body_track, fn }
    /* clang-format on */
    return fn;
}

typedef void (*CollisionTrackRegisters)(CollisionGroup *, KeyMotion *, float,
                                        Hit **, int);

static inline CollisionTrackRegisters collision_track_call(void)
{
    register CollisionTrackRegisters fn;
    /* clang-format off */
    asm { MOV.L register_collision_track, fn }
    /* clang-format on */
    return fn;
}

#define REGISTER_MOTION(func, object, motion, frame, hits, id)                 \
    do {                                                                       \
        push_points(0);                                                        \
        func()(object, motion, frame, hits, id);                               \
        pop_argument();                                                        \
    } while (0)
#else
#define body_call register_body_motion
#define collision_call register_collision_motion
#define body_track_call register_body_track
#define collision_track_call register_collision_track
#define REGISTER_MOTION(func, object, motion, frame, hits, id)                 \
    func(object, motion, frame, hits, id, 0)
#endif

#endif
