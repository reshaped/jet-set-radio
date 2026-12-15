#include <multiprec.h>
#include <string.h>

/* unpack value into its sign, 1 or -1, its biased exponent, and 7 bytes of
 * fraction with the leading bit at the top. a subnormal is normalized, with an
 * exponent of 0 or below. value must not be zero, for which _unpack never
 * returns */
void _unpack(long double value, signed char *sign, short *exponent,
             unsigned char *fraction)
{
    unsigned short *high;
    unsigned char word[4];

    /* the double's top halfword; the high word is the second in memory */
    high = (unsigned short *)&value + 3;
    *sign = (*high & 0x8000) == 0x8000 ? -1 : 1;
    *exponent = *high;
    *exponent = (*exponent & 0x7ff0) >> 4;
    _mvito4b(word, (const unsigned long *)(high - 1));
    memcpy(fraction, word + 1, 3);
    _mvito4b(word, (const unsigned long *)(high - 3));
    memcpy(fraction + 3, word, 4);
    /* shift the 52 fraction bits up below the top bit */
    _lsfts(fraction, 7, 3);
    if (*exponent > 0) {
        fraction[0] |= LEADING_BIT;
    } else {
        ++*exponent;
        fraction[0] &= 0x7f;
        while (!(fraction[0] & LEADING_BIT)) {
            _lsfts(fraction, 7, 1);
            --*exponent;
        }
    }
}
