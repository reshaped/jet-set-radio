/* exponential, without setting errno */
#include "runtime/classify_float.h"

extern float _in_ldexps(float x, int n);
extern const float _IFNANS;
extern const float _IFZEROS;
extern const float _IFINFS;
extern const float _IFONES;
extern const float _LOGE2S;
extern const float _NIFONES;

/* for f in [-0.5, 0.5] and t = f log 2, 2^f is about P(t) / P(-t).
 * numerator holds P's coefficients, of t^6 and so on down to 1. denominator
 * holds P(-t)'s, which negate the odd powers' */
static const float numerator[7] = {
    1.2648365697e-06F, 5.3142125125e-05F, 0.0010630326287F, 0.012757532066F,
    0.095685475506F,   0.42102249712F,    0.84204495698F,
};
static const float denominator[7] = {
    1.2648365697e-06F, -5.3142125125e-05F, 0.0010630326287F, -0.012757532066F,
    0.095685475506F,   -0.42102249712F,    0.84204495698F,
};

#pragma inline(series)

#include "runtime/whole_float.h"

static float series(float x, const float *coefficient)
{
    float sum;
    int i;

    sum = *coefficient++;
    i = 6;
    do {
        sum = (sum * x) + *coefficient++;
    } while (--i > 0);
    return sum;
}

/* e^x = 2^(x / log 2). _in_ldexps applies the whole part of x / log 2 as a
 * power of 2. the two series give 2 to the rest */
float _in_exps(float x)
{
    static const float one_over_log_two = 1.442695111F;
    int kind = classify(x);
    int power;
    float reduced;
    float part;
    float fraction;

    if (kind & CLASS_NAN) {
        return _IFNANS;
    } else if (kind & CLASS_ZERO) {
        return _IFONES;
    }
    if (((*(int *)&x & F32_EXP_MASK) >> F32_EXP_SHIFT) - F32_EXP_BIAS >= 15) {
        /* an |x| of 2^15 or more gives an infinity, or 0 for a negative x */
        if (kind & CLASS_NEGATIVE) {
            return _IFZEROS;
        } else {
            return _IFINFS;
        }
    }
    reduced = x * one_over_log_two;
    part = whole(reduced);
    power = (int)part;
    fraction = reduced - part;
    /* a fraction of a half or more in magnitude moves 1, with its sign, into
     * the power, leaving the fraction in [-0.5, 0.5] */
    if (((*(int *)&fraction & F32_EXP_MASK) >> F32_EXP_SHIFT) - F32_EXP_BIAS >=
        -1) {
        if (*(int *)&fraction & F32_SIGN_MASK) {
            fraction = _IFONES + fraction;
            power = power - 1;
        } else {
            fraction = _NIFONES + fraction;
            power = power + 1;
        }
    }
    reduced = _LOGE2S * fraction;
    part = series(reduced, numerator);
    part /= series(reduced, denominator);
    return _in_ldexps(part, power);
}
