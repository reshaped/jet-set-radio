#ifndef JGR_WHOLE_FLOAT_H
#define JGR_WHOLE_FLOAT_H

#include "runtime/float_bits.h"

#pragma inline(whole)

/* x truncated toward 0, with its sign kept, so -0.5 gives -0. an |x| of
 * 2^23 or more is whole already, and comes back as it is. so does an
 * infinity or a NaN */
static float whole(float x)
{
    union {
        float value;
        int bits;
    } word;
    int sign;

    word.value = x;
    sign = word.bits & F32_SIGN_MASK;
    if ((word.bits & F32_EXP_MASK) < F32_INT_LIMIT_EXP) {
        word.value = (float)(int)x;
    }
    word.bits |= sign;
    return word.value;
}

#endif
