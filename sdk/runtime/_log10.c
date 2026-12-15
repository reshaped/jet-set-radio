/* an estimate of a double's decimal exponent, for the number conversions */
#include <errno.h>
#include <multiprec.h>

/* value's kind, as one of multiprec.h's DUCHEK_ results */
extern int _duchek(long double value);

static long double split_exponent(long double value, int *exp);
static long double split_whole(long double value, long double *whole);

/* log10(2), to three places */
#define LOG10_TWO 0.301L
/* a double's top halfword: the exponent field of 0.5, and the sign and
 * fraction bits around it */
#define HALF_EXPONENT 0x3fe0
#define SIGN_FRACTION_BITS 0x800f
/* the exponent field less this is frexp's exponent, for a fraction in
 * [0.5, 1). it is one less than F64_EXP_BIAS */
#define FREXP_BIAS 1022
/* the bits of each of a double's two words */
#define WORD_BITS 32

/* frexp's binary exponent for value, times LOG10_TWO and truncated toward
 * zero. value must be finite: a NaN or an infinity sets errno and leaves the
 * exponent unset */
int _log10(long double value)
{
    int exp;
    long double whole;

#ifdef NONMATCHING
    /* split_exponent leaves exp unset for a NaN or an infinity. split_whole
     * leaves whole unset for one too, though exp * LOG10_TWO is never one.
     * GCC warns of both, so the port sets them first */
    exp = 0;
    whole = 0.0L;
#endif
    split_exponent(value, &exp);
    split_whole(exp * LOG10_TWO, &whole);
    return (int)whole;
}

/* split value as frexp does. value is the result times 2^*exp, and the
 * result's magnitude is in [0.5, 1). a zero gives 0 for both. a NaN sets errno
 * to ENUM and an infinity sets it to ERANGE. either returns all ones and
 * leaves *exp as it was */
static long double split_exponent(long double value, int *exp)
{
    unsigned char bytes[8];
    unsigned int keep = SIGN_FRACTION_BITS;
    unsigned char *at;
    int kind;

    if ((kind = _duchek(value))) {
        if (kind == DUCHEK_NAN) {
            errno = ENUM;
        }
        if (kind == DUCHEK_INFINITY) {
            errno = ERANGE;
        }
        ((unsigned long *)&value)[0] = -1;
        ((unsigned long *)&value)[1] = -1;
        return value;
    }
    if (value == 0.0) {
        *exp = 0;
        return 0.0;
    }
    at = (unsigned char *)&value;
    kind = *((unsigned short *)at + 3);
    *exp = (((unsigned int)kind >> 4) & F64_EXP_MAX) - FREXP_BIAS;
    if (!(*exp + FREXP_BIAS)) {
        /* a subnormal: shift the fraction left until its leading bit reaches
         * the implicit bit's place */
        ++*exp;
        *((unsigned short *)at + 3) &= keep;
        _mvito4b(bytes, (unsigned long *)at + 1);
        _mvito4b(bytes + 4, (unsigned long *)at);
        while (!(bytes[1] & 0x10)) {
            _lsft(bytes + 1, 7);
            --*exp;
        }
        _mvito4b(at + 4, (unsigned long *)bytes);
        _mvito4b(at, (unsigned long *)bytes + 1);
    }
    kind = HALF_EXPONENT;
    *((unsigned short *)at + 3) &= keep;
    *((unsigned short *)at + 3) |= kind;
    return value;
}

/* split value on the double's bits, as modf does, but with other results.
 * *whole gets 0 for a magnitude below 1 and value itself otherwise, which
 * _log10 truncates. the fraction returned is not modf's, and _log10 doesn't
 * read it. a NaN sets errno to ENUM and an infinity to ERANGE. either returns
 * all ones, with *whole unset */
static long double split_whole(long double value, long double *whole)
{
    int kind;
    int exp;

    if ((kind = _duchek(value))) {
        if (kind == DUCHEK_NAN) {
            errno = ENUM;
        }
        if (kind == DUCHEK_INFINITY) {
            errno = ERANGE;
        }
        ((unsigned long *)&value)[0] = -1;
        ((unsigned long *)&value)[1] = -1;
        return value;
    }
    exp = ((unsigned short *)((unsigned char *)&value + 6))[0];
    exp = ((unsigned int)exp >> 4 & F64_EXP_MAX) - F64_EXP_BIAS;
    if (exp < 0) {
        *whole = 0.0;
    } else {
        *whole = value;
        if (exp < F64_FRAC_BITS) {
            /* clear the fraction bits below the binary point, the whole low
             * word when there are 32 or more */
            if ((F64_FRAC_BITS - exp) / WORD_BITS > 0) {
                ((unsigned long *)&value)[0] = 0;
            }
            /* @bug for exponents 21 to 51, the mask meant for the low word
             * clears the high word's bits instead. _log10 ignores the fraction
             * that results */
            exp = -1UL << ((F64_FRAC_BITS - exp) % WORD_BITS);
            ((unsigned long *)&value)[1] &= exp;
        }
    }
    value -= *whole;
    if (*whole < 0.0) {
        ((unsigned char *)&value)[7] |= 0x80;
    }
    return value;
}
