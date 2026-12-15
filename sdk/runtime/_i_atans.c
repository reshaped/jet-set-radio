/* arc tangent, without setting errno */
#include "runtime/float_bits.h"

extern float _in_fmods(float x, float y, int *quotient);
extern float _in_ldexps(float x, int n);
extern float _app_atans(float x);
extern const float _IFNANS;
extern const float _IFZEROS;
extern const float _IFONES;
extern const float _HLFPAIS;
extern const float _QUOPAIS;
extern const float _NIFONES;
extern const float _NHALFS;
extern const float _NQUOTS;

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

/* atan x is atan |x| with x's sign. atan |x| is offset + atan r, with r held
 * in reduced. an |x| below 1 is r itself, with offset 0. above 1, offset is
 * pi/4 and r is (|x| - 1) / (|x| + 1). that r lies below 1 */
float _in_atans(float x)
{
    float offset;
    float reduced;
    float result;
    float magnitude;
    int eighth;
    int kind;
    static const float atan_quarter = 0.24497867748F;
    static const float atan_half = 0.46364760771F;
    static const float atan_three_quarters = 0.64350111037F;
    static const float three_quarters = 0.75F;
    static const float minus_three_quarters = -0.75F;
    static const float an_eighth = 0.125F;

    kind = classify(x);
    magnitude = x;
#ifdef NONMATCHING
    /* the port takes the sign from kind, which classify set from the same bit.
     * it compares magnitude with 2^32, where the original tests magnitude's
     * exponent */
    if (kind & CLASS_NEGATIVE) {
        magnitude = -magnitude;
    }
    if (kind & CLASS_NAN) {
        result = _IFNANS;
    } else if ((kind & CLASS_INFINITE) || magnitude >= 0x1p32F) {
#else
    if (*(int *)&magnitude & F32_SIGN_MASK) {
        magnitude = -magnitude;
    }
    if (kind & CLASS_NAN) {
        result = _IFNANS;
    } else if (((*(int *)&magnitude & F32_EXP_MASK) >> F32_EXP_SHIFT) -
                   F32_EXP_BIAS >=
               32) {
#endif
        /* an |x| of 2^32 or more gives pi/2 with x's sign */
        result = _HLFPAIS;
        if (kind & CLASS_NEGATIVE) {
            result = -result;
        }
    } else if (kind & CLASS_ZERO) {
        result = x;
    } else {
        if (magnitude < _IFONES) {
            offset = _IFZEROS;
            reduced = magnitude;
        } else if (_IFONES == magnitude) {
            result = _QUOPAIS;
            if (kind & CLASS_NEGATIVE) {
                result = -result;
            }
            return result;
        } else {
            offset = _QUOPAIS;
            reduced = (_NIFONES + magnitude) / (_IFONES + magnitude);
        }
        _in_fmods(reduced, an_eighth, &eighth);
        /* atan r = atan b + atan((r - b) / (1 + r b)), for b the multiple
         * of 0.25 nearest r. eighth is the whole part of 8 r. the cases pair
         * its values: 0 takes b = 0, 1 and 2 take 0.25, 3 and 4 take 0.5, 5
         * and 6 take 0.75, and 7 and 8 take 1 */
#ifdef NONMATCHING
        /* never returned: every eighth from 0 to 8 has a case */
        result = offset + _QUOPAIS;
#endif
        switch (eighth) {
        case 0:
            result = offset + _app_atans(reduced);
            break;
        case 1:
        case 2:
            result = offset + atan_quarter +
                     _app_atans((_NQUOTS + reduced) /
                                (_IFONES + _in_ldexps(reduced, -2)));
            break;
        case 3:
        case 4:
            result = offset + atan_half +
                     _app_atans((_NHALFS + reduced) /
                                (_IFONES + _in_ldexps(reduced, -1)));
            break;
        case 5:
        case 6:
            result = offset + atan_three_quarters +
                     _app_atans((reduced + minus_three_quarters) /
                                (_IFONES + (reduced * three_quarters)));
            break;
        /* under round to nearest, r can round up to 1, which makes an eighth
         * of 8 */
        case 7:
        case 8:
            result = offset + _QUOPAIS +
                     _app_atans((_NIFONES + reduced) / (_IFONES + reduced));
            break;
        }
        if (kind & CLASS_NEGATIVE) {
            result = -result;
        }
    }
    return result;
}
