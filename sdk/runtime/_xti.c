#include <multiprec.h>
#include <string.h>

extern int _allzero(const unsigned char *bytes, int n);
extern void _unpack(long double value, signed char *sign, short *exponent,
                    unsigned char *fraction);
extern int _log10(long double value);
extern void _pow5(int n, unsigned char *bytes);
extern void _calcnpw(short exponent, unsigned char *fraction, int n,
                     unsigned char *integer);

/* split value into its sign, 1 or -1, in *sign, and a magnitude of integer
 * times 10^*scale. integer is 8 bytes, most significant first, and holds the
 * magnitude rounded to digits decimal digits. a zero gives 0 for both.
 * return XTI_POSITIVE_INFINITY or XTI_NEGATIVE_INFINITY for an infinity,
 * XTI_NAN for a NaN, and XTI_FINITE otherwise. an infinity or a NaN leaves
 * integer and *scale unset */
int _xti(long double value, int digits, unsigned char *integer, int *scale,
         signed char *sign)
{
    unsigned char *bytes;
    unsigned char fraction[8];
    unsigned char upper[8];
    unsigned char lower[8];
    unsigned char copy[8];
    short raised;
    int i;
    int shift;
    int byte_bits;
    short exponent;

    byte_bits = 8;
    raised = 0;
    bytes = (unsigned char *)&value;

    /* zero of either sign, which _unpack does not take */
    if ((bytes[7] & 0x7f) == 0 && _allzero(bytes, 7)) {
        for (i = 0; i < 8; i++) {
            integer[i] = 0;
        }
        *scale = 0;
        if (bytes[7] & 0x80) {
            *sign = -1;
        } else {
            *sign = 1;
        }
        return XTI_FINITE;
    }
    _unpack(value, sign, &exponent, fraction);
    if (*sign == -1) {
        ((unsigned char *)&value)[7] &= 0x7f;
    }
    if (exponent == F64_EXP_MAX) {
        if (bytes[6] == 0xf0 && _allzero(bytes, 6)) {
            if (*sign == 1) {
                return XTI_POSITIVE_INFINITY;
            } else if (*sign == -1) {
                return XTI_NEGATIVE_INFINITY;
            }
        } else {
            return XTI_NAN;
        }
    }
    exponent -= F64_EXP_BIAS;
    /* _log10 truncates toward zero, which rounds a negative estimate up. so
     * the estimate for a value below 1 is one less than _log10's */
    if (exponent >= 0) {
        i = _log10(value);
    } else {
        i = _log10(value) - 1;
    }
    fraction[7] = 0;
    *scale = i - digits + 1;
    /* upper gets 10^digits and lower 10^(digits - 1), the bounds on integer.
     * each is 5 to that power shifted left as many bits */
    _pow5(digits, upper);
    shift = digits / byte_bits;
    for (i = 0; i < 8 - shift; i++) {
        upper[i] = upper[i + shift];
    }
    for (; i < 8; i++) {
        upper[i] = 0;
    }
    _lsfts(upper, 8, digits - (shift * 8));
    _pow5(digits - 1, lower);
    shift = (digits - 1) / byte_bits;
    for (i = 0; i < 8 - shift; i++) {
        lower[i] = lower[i + shift];
    }
    for (; i < 8; i++) {
        lower[i] = 0;
    }
    _lsfts(lower, 8, digits - 1 - (shift * 8));
    /* adjust the scale until the magnitude in integer lies between the
     * bounds. once raised, the scale is never lowered again */
retry:
    _calcnpw(exponent, fraction, *scale, integer);
    memcpy(copy, integer, 8);
    if (memcmp(copy, upper, 8) > 0) {
        raised = 1;
        ++*scale;
        goto retry;
    }
    memcpy(copy, integer, 8);
    if (memcmp(copy, upper, 8) == 0) {
        ++*scale;
        _calcnpw(exponent, fraction, *scale, integer);
    } else {
        memcpy(copy, integer, 8);
        if (memcmp(copy, lower, 8) < 0 && raised == 0) {
            --*scale;
            goto retry;
        }
    }
    return XTI_FINITE;
}
