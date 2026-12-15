/* natural logarithm, without setting errno */
#include "runtime/float_bits.h"

extern const float _IFNANS;
extern const float _IFZEROS;
extern const float _IFINFS;
extern const float _IFONES;
extern const float _HALFS;
extern const float _LOGE2S;
extern const float _NIFINFS;

static const float root_two = 1.4142136276F;
static const float minus_root_two = -1.4142136276F;
/* the coefficients of reduced^15, reduced^13 and so on down to reduced */
static const float coefficients[8] = {
    0.13237528689F, 0.15387740359F, 0.18181758747F, 0.22222222574F,
    0.28571430221F, 0.40000000969F, 0.66666669399F, 2.0F,
};

#include "runtime/classify_float.h"

#pragma inline(series)

static float series(float square)
{
    const float *coefficient = coefficients;
    float sum = *coefficient++;
    int i = 7;

    do {
        sum = (sum * square) + *coefficient++;
    } while (--i > 0);
    return sum;
}

float _in_logs(float x)
{
    float fraction;
    float power;
    float reduced;
    float result;
    int kind = classify(x);

    if (kind & CLASS_NAN) {
        return _IFNANS;
    } else if (kind & CLASS_ZERO) {
        return _NIFINFS;
    } else if (kind & CLASS_NEGATIVE) {
        return _IFNANS;
    } else if (kind & CLASS_INFINITE) {
        return _IFINFS;
    }
    if (x == _IFONES) {
        return _IFZEROS;
    }
    /* a positive normal x is fraction times 2^e, for fraction in [1, 2). so
     * log x = power + log(fraction / root 2), for power = (e + 0.5) log 2 */
    fraction = x;
    *(int *)&fraction &= F32_EXP_CLEAR_MASK;
    *(int *)&fraction |= F32_ONE_BITS;
    power = (((*(int *)&x & F32_EXP_MASK) >> F32_EXP_SHIFT) - F32_EXP_BIAS +
             _HALFS) *
            _LOGE2S;
    /* reduced is (fraction - root 2) / (fraction + root 2). the series in
     * reduced gives log(fraction / root 2) */
    reduced = (fraction + minus_root_two) / (fraction + root_two);
    result = reduced * series(reduced * reduced);
    return power + result;
}
