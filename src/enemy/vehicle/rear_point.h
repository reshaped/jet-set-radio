#ifndef JGR_REAR_POINT_H
#define JGR_REAR_POINT_H

#include "motion/vec3.h"

/* the original loads and stores the point's words in the order below. the
 * asm keeps the original's move of dst through a scratch register. that
 * register is R0 in REGISTER_VEHICLE and R2 in REGISTER_REAR */
static inline void copy_rear_point(Vec3 *dst, const Vec3 *src)
{
#ifdef __MWERKS__
    typedef struct {
        unsigned x, y, z;
    } PointWords;
    const PointWords *in = (const PointWords *)src;
    register PointWords *out;
    unsigned x = in->x;
    unsigned y, z;

    out = (PointWords *)dst;
    /* clang-format off */
    asm {
        .set noreorder
#ifdef REGISTER_VEHICLE
        MOV out, R0
        MOV R0, out
#else
        MOV out, R2
        MOV R2, out
#endif
        .set reorder
    }
    /* clang-format on */
    y = in->y;
    out->x = x;
    out->y = y;
    z = in->z;
    out->z = z;
#else
    *dst = *src;
#endif
}

#endif
