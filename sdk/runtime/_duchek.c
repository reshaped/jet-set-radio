#include <multiprec.h>

/* a double's high word holds its sign, its exponent and the top 20 bits of
 * its fraction. these mask the exponent and those fraction bits */
#define HIGH_EXP_MASK 0x7ff00000
#define HIGH_FRAC_MASK 0x000fffff

int _duchek(long double value)
{
    /* value's high word, with its sign and exponent, is the second in memory */
    unsigned long *word = (unsigned long *)&value + 1;

    if ((*word & HIGH_EXP_MASK) != HIGH_EXP_MASK) {
        return DUCHEK_FINITE;
    }
    if (*word & HIGH_FRAC_MASK) {
        return DUCHEK_NAN;
    }
    if (*--word) {
        return DUCHEK_NAN;
    }
    return DUCHEK_INFINITY;
}
