#ifndef JGR_PLAYER_SURFACE_H
#define JGR_PLAYER_SURFACE_H

#include "player/player_ground_frame.h"
#include "system/member_offset.h"
#include "collision/segment_call.h"

#define TRANSFORM_POINT(out, point)                                            \
    transform_player_point(&(out), (point).x, (point).y, (point).z)

#ifdef __MWERKS__
/* register_capsule, typed with the five arguments that travel in registers.
 * the sweeps below push its last three themselves, and pop_capsule_arguments
 * takes them off after the call */
typedef void (*CapsuleCall)(Capsule *, Vec3 *, Vec3 *, Vec3 *, float);
typedef int (*MatrixPop)(void);

static inline CapsuleCall capsule_call(void)
{
    register CapsuleCall fn;
    /* clang-format off */
    asm { MOV.L register_capsule, fn }
    /* clang-format on */
    return fn;
}

static inline void pop_capsule_arguments(void)
{
    register unsigned *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += 3;
    /* clang-format off */
    asm {
        .set noreorder
        MOV sp, R15
        .set reorder
    }
    /* clang-format on */
}

/* POP_SURFACE_MATRIX() calls njPopMatrixEx through the address this asm
 * loads into R0 */
static inline MatrixPop surface_pop(void)
{
    register MatrixPop fn;
    /* clang-format off */
    asm {
        MOV.L njPopMatrixEx, R0
        MOV R0, fn
    }
    /* clang-format on */
    return fn;
}

#define POP_SURFACE_MATRIX() surface_pop()()

/* FIRST_SWEEP reads its end, the caller's a, at R15 + 12 once it has pushed
 * three words. a must therefore lie at the bottom of the caller's frame. the
 * port passes &a */
#define FIRST_SWEEP(radius_field)                                              \
    do {                                                                       \
        int mask = bounds->type;                                               \
        unsigned point = MEMBER_OFFSET(Player, contact_points[0]);             \
        unsigned radius = MEMBER_OFFSET(HitStats, radius_field);               \
        unsigned list = MEMBER_OFFSET(Player, secondary_hits[0]);              \
        push_int_argument(mask);                                               \
        push_int_argument(player->task.id);                                    \
        push_int_argument((int)((char *)player + list));                       \
        capsule_call()(player->capsules[0], &player->contact_points[0],        \
                       (Vec3 *)((char *)player + point),                       \
                       segment_local(3 * sizeof(int)),                         \
                       *(float *)((char *)player->stats + radius));            \
        pop_capsule_arguments();                                               \
    } while (0)

#define NEXT_SWEEP(index, endpoint, radius_field, list)                        \
    do {                                                                       \
        unsigned point = MEMBER_OFFSET(Player, contact_points[index]);         \
        push_int_argument(bounds->type);                                       \
        push_int_argument(player->task.id);                                    \
        push_int_argument((int)&player->secondary_hits[list]);                 \
        capsule_call()(player->capsules[index],                                \
                       &player->contact_points[index],                         \
                       (Vec3 *)((char *)player + point), endpoint,             \
                       player->stats->radius_field);                           \
        pop_capsule_arguments();                                               \
    } while (0)
#else
#define POP_SURFACE_MATRIX() njPopMatrixEx()
#define FIRST_SWEEP(radius_field) NEXT_SWEEP(0, &a, radius_field, 0)
#define NEXT_SWEEP(index, endpoint, radius_field, list)                        \
    register_capsule(                                                          \
        player->capsules[index], &player->contact_points[index],               \
        &player->contact_points[index], endpoint, player->stats->radius_field, \
        &player->secondary_hits[list], player->task.id, bounds->type)
#endif

/* sweep the capsules of the caller's player from their contact_points to the
 * caller's a, b and c. each contact point then moves to its end. the second
 * and third sweeps reach b and c through p1 and p2, which must point there.
 * the caller's bounds->type is each sweep's mask. capsules 0 and 1 take the
 * HitStats field radius_field names, and their hits go to secondary_hits[0].
 * capsule 2 takes contact_radius, and its hits go to secondary_hits[1] */
#define SURFACE_CONTACTS(radius_field)                                         \
    do {                                                                       \
        FIRST_SWEEP(radius_field);                                             \
        player->contact_points[0] = a;                                         \
        NEXT_SWEEP(1, p1, radius_field, 0);                                    \
        player->contact_points[1] = b;                                         \
        NEXT_SWEEP(2, p2, contact_radius, 1);                                  \
        player->contact_points[2] = c;                                         \
    } while (0)

#endif
