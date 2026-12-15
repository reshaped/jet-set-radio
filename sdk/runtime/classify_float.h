#ifndef JGR_CLASSIFY_FLOAT_H
#define JGR_CLASSIFY_FLOAT_H

#include "runtime/float_bits.h"

/* classify returns CLASS_ZERO for a zero, CLASS_INFINITE for an infinity
 * and CLASS_NAN for a NaN. it returns 0 for any other x. it adds
 * CLASS_NEGATIVE whenever x's sign bit is set, even on a -0 or a NaN */
enum { CLASS_NAN = 1, CLASS_INFINITE = 2, CLASS_ZERO = 4, CLASS_NEGATIVE = 8 };

#pragma inline(classify)

/* the port tests for a NaN by its bits. -ffast-math lets GCC take x != x as
 * false */
static int classify(float x)
{
    int kind = 0;
    union {
        float value;
        int bits;
    } word;

    word.value = x;
    if (word.bits < 0) {
        kind = CLASS_NEGATIVE;
    }
    if (x == 0.0F) {
        kind |= CLASS_ZERO;
    } else if ((word.bits & F32_ABS_MASK) == F32_EXP_MASK) {
        kind |= CLASS_INFINITE;
#ifdef NONMATCHING
    } else if ((word.bits & F32_ABS_MASK) > F32_EXP_MASK) {
#else
    } else if (x != x) {
#endif
        kind |= CLASS_NAN;
    }
    return kind;
}

#endif
