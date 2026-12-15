/* floating-point remainder, without setting errno */

extern const float _IFNANS;

#include "runtime/whole_float.h"

/* the remainder of x / y: |x| less |y| times |x / y| truncated, with x's
 * sign. *quotient gets |x / y| truncated. it can't hold one of 2^32 or
 * more, which the remainder still uses. a NaN or infinite x, or a NaN or zero
 * y, gives a NaN. an infinite y gives x. either sets *quotient to 0 */
float _in_fmods(float x, float y, int *quotient)
{
    union {
        float value;
        int bits;
    } dividend, divisor, result;
    int sign;
    float integral;

    dividend.value = x;
    divisor.value = y;
    if ((dividend.bits & F32_EXP_MASK) == F32_EXP_MASK ||
        ((divisor.bits & F32_EXP_MASK) == F32_EXP_MASK &&
         (divisor.bits & F32_FRAC_MASK) != 0) ||
        divisor.value == 0.0F) {
        *quotient = 0;
        result.value = _IFNANS;
    } else if ((divisor.bits & F32_EXP_MASK) == F32_EXP_MASK) {
        *quotient = 0;
        result.value = x;
    } else {
        sign = dividend.bits & F32_SIGN_MASK;
        dividend.bits &= F32_ABS_MASK;
        divisor.bits &= F32_ABS_MASK;
        integral = whole(dividend.value / divisor.value);
        *(unsigned int *)quotient = (unsigned int)integral;
        result.value = dividend.value - integral * divisor.value;
        result.bits |= sign;
    }
    return result.value;
}
