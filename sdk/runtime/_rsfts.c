/* shift the n bytes at bytes, most significant first, right by bits. return
 * 1 if a set bit leaves the bottom, else 0. bits must be 0 to 8. a shift of 8
 * moves nothing */
/* @bug a shift of 8 returns an undefined value */
int _rsfts(unsigned char *bytes, int n, short bits)
{
    int i;
    int mask;
    short rest;
    unsigned char carry;
    unsigned char low;

    rest = 8 - bits;
    if (rest != 0) {
        mask = 0xff >> rest;
        carry = 0;
        for (i = 0; i < n; ++i) {
            low = *bytes & mask;
            *bytes >>= bits;
            *bytes |= carry;
            carry = low << rest;
            bytes = bytes + 1;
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
