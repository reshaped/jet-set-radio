#include <multiprec.h>
#include <string.h>

extern int _rsft(unsigned char *bytes, int n);
extern int _sub(int mode, unsigned char *to, const unsigned char *from, int n);

/* the quotient's bits: the 64 a fraction holds, then the two after them
 * that _rnd reads */
#define QUOTIENT_BITS 66

void _div64(short *divisor_exponent, unsigned char *divisor,
            short dividend_exponent, unsigned char *dividend)
{
    unsigned char rest[12];
    unsigned char by[12];
    unsigned char quotient[16];
    int i;

    memset(rest, 0, 4);
    memcpy(&rest[4], dividend, 8);
    memset(by, 0, 4);
    memcpy(&by[4], divisor, 8);
    memset(quotient, 0, 16);

    /* restoring long division, a quotient bit a pass. the first bit is 1 when
     * the dividend is at least the divisor */
    for (i = 0; i < QUOTIENT_BITS; i++) {
        _lsft(quotient, 12);
        if (_sub(0, rest, by, 12) >= 0) {
            quotient[11]++;
        } else {
            _add(rest, by, 12);
        }
        _lsft(rest, 12);
    }
    /* two shifts right bring that first bit to the top of quotient[4]. the
     * result's 9 bytes start there */
    for (i = 0; i < 2; i++) {
        _rsft(quotient, 16);
    }

    if (rest[0] || rest[1] || rest[2] || rest[3] || rest[4] || rest[5] ||
        rest[6] || rest[7] || rest[8] || rest[9] || rest[10] || rest[11]) {
        quotient[12] |= STICKY_MASK;
    }

    *divisor_exponent = dividend_exponent - *divisor_exponent;

    if (quotient[4] || quotient[5] || quotient[6] || quotient[7] ||
        quotient[8] || quotient[9] || quotient[10] || quotient[11] ||
        quotient[12]) {
        while (!(quotient[4] & LEADING_BIT)) {
            _lsft(&quotient[4], 9);
            --*divisor_exponent;
        }
    }
    memcpy(divisor, &quotient[4], 9);
}
