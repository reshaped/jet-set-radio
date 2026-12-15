#include <multiprec.h>
#include <string.h>

extern int _rsfts(unsigned char *bytes, int n, short bits);
extern int _rnd(unsigned char *bytes, int bits);

/* the bit that stands for 2^0, the last of integer's 64. bits are numbered
 * from 0 at the top, as _setsbit counts them. multiprec.h's STICKY_BIT is
 * the third after this one */
#define ONES_BIT 63

/* divide the 8-byte fraction, with its exponent, by 10^n. integer gets the
 * quotient as 8 bytes, most significant first, rounded by _rnd to a whole
 * number. the quotient must be from 1/8 to below 2^64 */
void _calcnpw(short exponent, unsigned char *fraction, int n,
              unsigned char *integer)
{
    short power;
    unsigned char scaled[9];
    short shift;
    short bytes;
    short i;
    short byte_bits = 8;

    if (n > 0) {
        _power(n, &power, scaled);
        _div64(&power, scaled, exponent, fraction);
    } else {
        _power(-n, &power, scaled);
        _mult64(&power, scaled, exponent, fraction);
    }
    /* a shift right by shift puts the bit for 2^0 at ONES_BIT. the bit it
     * moves to STICKY_BIT is made sticky first */
    shift = ONES_BIT - power;
    bytes = shift / byte_bits;
    _setsbit(scaled, 9, STICKY_BIT - shift);
    for (i = 8; i >= bytes; --i) {
        scaled[i] = scaled[i - bytes];
    }
    for (; i >= 0; --i) {
        scaled[i] = 0;
    }
    _rsfts(scaled, 9, shift - (bytes * 8));
    power = ONES_BIT;
    _rnd(scaled, 64);
    memcpy(integer, scaled, 8);
}
