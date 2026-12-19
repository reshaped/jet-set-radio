#ifndef JGR_MOTION_MATH_H
#define JGR_MOTION_MATH_H

/* Ninja's square root. a negative value gives -sqrt(-value) in the original,
 * and 0 in the port */
float njSqrt(float value);

/* the square root of x. the original gives x to FSQRT unchecked, and the port
 * returns 0 for a negative x */
float game_sqrt(float x);

/* value moved by step toward target, or target itself when it lies less than
 * step away */
float approach_value(float value, float target, float step);

/* atan2(y, x) in 1/65536 turns, from -0x7fff to 0x8000. x and y both zero
 * give a quarter turn */
int game_angle(float y, float x);

#ifdef NONMATCHING
/* Read the source bits directly. Fast-math can fold a finiteness test
 * away once its argument is a floating-point value. */
static inline int finite_float_at(const float *value)
{
    enum { EXPONENT = 0x7f800000 };
    unsigned bits;
    __builtin_memcpy(&bits, __builtin_assume_aligned(value, _Alignof(float)),
                     sizeof bits);
    return (bits & EXPONENT) != EXPONENT;
}

static inline int finite_float(float value)
{
    return finite_float_at(&value);
}
#endif

#endif
