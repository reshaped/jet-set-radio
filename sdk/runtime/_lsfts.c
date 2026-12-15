#include <multiprec.h>

int _lsfts(unsigned char *bytes, int n, short bits)
{
    short rest;
    int mask;
    int i;
    unsigned char carry;
    unsigned char high;

    rest = 8 - bits;
    if (rest != 0) {
        mask = 0xff << rest;
        carry = 0;
        for (i = n - 1; i >= 0; i--) {
            high = bytes[i] & mask;
            bytes[i] <<= bits;
            bytes[i] |= carry;
            carry = high >> rest;
        }
        if (carry != 0) {
            return 1;
        }
        return 0;
    }
    /* @bug a shift of 8 leaves the return value undefined */
#ifdef NONMATCHING
    return 0;
#endif
} /* NOLINT(clang-diagnostic-return-type) */
