/* round the number at bytes to its first bits bits, by the three bits after
 * them. it rounds up for 101, 110 or 111, and to even for 100. return 1 for a
 * carry out of the first byte, else 0. a carry leaves every kept bit 0. the
 * discarded bits stay as they were. bits must be above 0.
 *
 * the three bits come from bytes[bits / 8] alone, and any past that byte
 * count as 0. that byte must be readable. when bits is a multiple of 8, it
 * is the byte after the kept bytes */
int _rnd(unsigned char *bytes, int bits)
{
    int byte_bits = 8;
    int round_up = 0;
    unsigned char *cut;
    unsigned char *last;
    unsigned char cut_mask;
    unsigned char below_mask;
    unsigned char next_mask;
    unsigned char last_mask;

    cut = bytes + (bits / byte_bits);
    cut_mask = 0x80 >> (bits % byte_bits);
    below_mask = cut_mask >> 1;
    next_mask = below_mask >> 1;
    last = bytes + ((bits - 1) / byte_bits);
    last_mask = 0x80 >> ((bits - 1) % byte_bits);
    if (!(*cut & cut_mask)) {
    } else if ((*cut & below_mask) || (*cut & next_mask)) {
        round_up = 1;
    } else if (*last & last_mask) {
        round_up = 1;
    } else {
    }
    if (round_up == 1) {
        /* @bug a carry out of the first byte moves last below bytes. the
         * loop then tests *last ahead of last >= bytes, so it reads the byte
         * before the buffer */
        while ((*last & last_mask) && last >= bytes) {
            *last &= ~last_mask;
            last_mask <<= 1;
            if (last_mask == 0) {
                last--;
                last_mask = 1;
            }
        }
        if (last >= bytes) {
            *last |= last_mask;
        } else {
            return 1;
        }
    }
    return 0;
}
