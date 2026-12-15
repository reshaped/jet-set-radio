/* scaling by a power of 2, without setting errno */
#include "runtime/float_bits.h"

extern const float _IFNANS;
extern const float _IFZEROS;
extern const float _IFINFS;
extern const float _NIFZEROS;
extern const float _NIFINFS;

/* x times 2^n, by adding n to x's exponent. a result too large for a float
 * is an infinity. one too small for a normal float is a zero. each has x's
 * sign. a denormal x counts as a zero */
float _in_ldexps(float x, int n)
{
    union {
        float value;
        int bits;
    } word;
    int exponent;

    word.value = x;
    exponent = word.bits & F32_EXP_MASK;
    if (exponent == F32_EXP_MASK) {
        if ((word.bits & F32_FRAC_MASK) == 0) {
            if ((word.bits & F32_SIGN_MASK) == 0) {
                return _IFINFS;
            }
            return _NIFINFS;
        }
        return _IFNANS;
    }
    if (exponent <= 0) {
        if ((word.bits & F32_SIGN_MASK) == 0) {
            return _IFZEROS;
        }
        return _NIFZEROS;
    }
    exponent = (exponent >> F32_EXP_SHIFT) + n;
    if (exponent <= 0 || exponent >= F32_EXP_MAX) {
        if (n >= 0) {
            if ((word.bits & F32_SIGN_MASK) == 0) {
                return _IFINFS;
            }
            return _NIFINFS;
        }
        if ((word.bits & F32_SIGN_MASK) == 0) {
            return _IFZEROS;
        }
        return _NIFZEROS;
    }
    word.bits = (word.bits & F32_SIGN_MASK) | (exponent << F32_EXP_SHIFT) |
                (word.bits & F32_FRAC_MASK);
    return word.value;
}
