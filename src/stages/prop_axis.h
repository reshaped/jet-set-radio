#ifndef JGR_PROP_AXIS_H
#define JGR_PROP_AXIS_H

#ifdef __MWERKS__
static inline void copy_axis(register Vec3 *out, register Vec3 *axis)
{
    /* clang-format off */
    asm {
        MOV axis, R4
        MOV.L @R4, R3
        MOV out, R5
        MOV.L @(4,R4), R2
        MOV.L R3, @R5
        MOV.L R2, @(4,R5)
        MOV.L @(8,R4), R2
        MOV.L R2, @(8,R5)
    }
    /* clang-format on */
}
#else
#define copy_axis(out, axis) (*(out) = *(axis))
#endif

#endif
