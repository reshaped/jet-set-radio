#pragma optimization_level 0
#include "system/jpeg_codec.h"

/* jpeg_read_dc and jpeg_read_ac take JPEG_CODE_BITS bits and search table,
 * in symbol order, for the code they start with. bit_position then steps back
 * over the bits past that code. a value whose first bit is 0 is negative, as
 * T.81 codes it */
int jpeg_read_dc(JpegDecoder *decoder, short *value, HuffmanCode *table)
{
    int status = 0;
    unsigned short bits = 0;
    unsigned short length = 0;
    int i;
    if ((status = jpeg_read_bits(decoder, (short *)&bits, JPEG_CODE_BITS)) <
        0) {
        return status;
    }
    for (i = 0; i < JPEG_DC_SYMBOLS; ++i) {
        length = table->length;
#ifdef NONMATCHING
        if (length >= 1 && length <= JPEG_CODE_BITS &&
            ((bits & 0xffff) >> (JPEG_CODE_BITS - length)) == table->code) {
            goto found;
        }
#else
        if (length &&
            ((bits & 0xffff) >> (JPEG_CODE_BITS - length)) == table->code) {
            goto found;
        }
#endif
        ++table;
    }
    return -1;
found:
    decoder->bit_position -= JPEG_CODE_BITS - length;
    if (i) {
        if ((status = jpeg_read_bits(decoder, value, i)) < 0) {
            return status;
        }
        if (!(*value & (1 << (i - 1)))) {
            *value -= (1 << i) - 1;
        }
    } else {
        *value = 0;
    }
    return 0;
}

int jpeg_read_ac(JpegDecoder *decoder, short *value, HuffmanCode *table,
                 int *zeros)
{
    int status = 0;
    unsigned short bits = 0;
    unsigned short length = 0;
    int i;
    if ((status = jpeg_read_bits(decoder, (short *)&bits, JPEG_CODE_BITS)) <
        0) {
        return status;
    }
    for (i = 0; i < JPEG_AC_SYMBOLS; ++i) {
        length = table->length;
#ifdef NONMATCHING
        if (length >= 1 && length <= JPEG_CODE_BITS &&
            ((bits & 0xffff) >> (JPEG_CODE_BITS - length)) == table->code) {
            goto found;
        }
#else
        if (length &&
            ((bits & 0xffff) >> (JPEG_CODE_BITS - length)) == table->code) {
            goto found;
        }
#endif
        ++table;
    }
    return -1;
found:
    *zeros = i >> 4;
    i &= 15;
    decoder->bit_position -= JPEG_CODE_BITS - length;
    if (i) {
        if ((status = jpeg_read_bits(decoder, value, i)) < 0) {
            return status;
        }
        if (!(*value & (1 << (i - 1)))) {
            *value -= (1 << i) - 1;
        }
    } else {
        *value = 0;
    }
    return 0;
}
