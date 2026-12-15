#include <multiprec.h>
#include <string.h>

extern void _mult(const unsigned char *a, const unsigned char *b,
                  unsigned char *product);

void _mult64(short *a_exponent, unsigned char *a, short b_exponent,
             const unsigned char *b)
{
    unsigned char product[16];

    *a_exponent = *a_exponent + b_exponent;
    _mult(a, b, product);
    if (product[0] & LEADING_BIT) {
        *a_exponent = *a_exponent + 1;
    } else {
        _lsft(product, 16);
    }
    _setsbit(product, 16, STICKY_BIT);
    product[8] &= ROUND_MASK;
    memcpy(a, product, 9);
}
