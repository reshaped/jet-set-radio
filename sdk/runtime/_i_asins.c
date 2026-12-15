/* arc sine, without setting errno */
#include <mathf.h>
#include "runtime/float_bits.h"

extern float _in_atans(float x);
extern float _in_ldexps(float x, int n);
extern const float _IFNANS;
extern const float _IFONES;
extern const float _HALFS;
extern const float _HLFPAIS;

/* classify returns CLASS_ZERO for a zero, CLASS_INFINITE for an infinity
 * and CLASS_NAN for a NaN. it returns 0 for any other x. it adds
 * CLASS_NEGATIVE whenever x's sign bit is set, even on a -0 or a NaN */
enum { CLASS_NAN = 1, CLASS_INFINITE = 2, CLASS_ZERO = 4, CLASS_NEGATIVE = 8 };

#pragma inline(classify)

/* the port tests for a NaN by its bits. -ffast-math lets GCC take x != x as
 * false */
static unsigned int classify(float x)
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

/* asin x = 2 atan t, for t = tan(asin x / 2). t is x / (1 + sqrt(1 - x * x)) */
float _in_asins(float x)
{
    int kind = classify(x);
    float magnitude;
    float result;

    if (kind & CLASS_NAN) {
        result = _IFNANS;
        return result;
    }
    magnitude = x;
#ifdef NONMATCHING
    /* the port takes the sign from kind, which classify set from the same
     * bit */
    if (kind & CLASS_NEGATIVE) {
        magnitude = -magnitude;
    }
#else
    if (*(int *)&magnitude & F32_SIGN_MASK) {
        magnitude = -magnitude;
    }
#endif
    if (magnitude > _IFONES) {
        result = _IFNANS;
    } else if (magnitude == _IFONES) {
        result = _HLFPAIS;
        if (kind & CLASS_NEGATIVE) {
            result = -result;
        }
    } else if (kind & CLASS_ZERO) {
        result = x;
    } else {
        /* t is also (1 - sqrt(1 - x * x)) / x. that form serves an |x| of a
         * half or more */
        if (_HALFS > magnitude) {
            result = x / (_IFONES + sqrtf(_IFONES - (x * x)));
        } else {
            result = (_IFONES - sqrtf(_IFONES - (x * x))) / x;
        }
        result = _in_ldexps(_in_atans(result), 1);
    }
    return result;
}
