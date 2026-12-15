/* the C runtime's double math */
#ifndef MATH_H
#define MATH_H

#ifdef NONMATCHING
#define _builtin_sqrtf __builtin_sqrtf
#define _builtin_fabsf __builtin_fabsf
#define fabsf __builtin_fabsf
#define INFINITY __builtin_inff()
/* nonzero if x is an infinity of either sign. it tests x's bits: the port's
 * -ffast-math lets GCC assume that no float is infinite */
static inline int sh4_isinf(float x)
{
    enum { SH4_ISINF_ABS_MASK = 0x7fffffffU, SH4_ISINF_EXP_MASK = 0x7f800000U };
    union {
        float value;
        unsigned bits;
    } word = {x};
    return (word.bits & SH4_ISINF_ABS_MASK) == SH4_ISINF_EXP_MASK;
}
#define isinf(x) sh4_isinf(x)
#endif

double frexp(double value, int *exp);
double atan2(double y, double x);
double cos(double x);
/* sqrt is _builtin_sqrtf, SHC's float square root. that is right only where
 * double is float. SHC's -fpu=single and the port's -m4-single-only make it
 * so */
#define sqrt _builtin_sqrtf

double log10(double x);

#endif
