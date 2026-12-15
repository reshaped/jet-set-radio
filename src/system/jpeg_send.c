#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_spill.h"

typedef struct {
    unsigned short pad;
    JpegSlot status;
} JpegLastResult;

#define JPEG_TRY(slot, call)                                                   \
    if ((JPEG_INT(slot) = (call), status = JPEG_INT(slot),                     \
         JPEG_INT(slot) < 0))                                                  \
    return status

/* jpeg_send_dc and jpeg_send_ac send a negative value as value - 1. the low
 * bits of value - 1 are the magnitude's complement, as T.81 codes them */
int jpeg_send_dc(JpegEncoder *encoder, short value, HuffmanCode *codes)
{
    int status = 0;
    short length = jpeg_magnitude(value);
    JpegSlot prefix, size, code;
    JpegLastResult amplitude;

#ifdef NONMATCHING
    if (length < 0 || length >= JPEG_DC_SYMBOLS) {
        return -1;
    }
#endif
    JPEG_INT(prefix) = length;
    JPEG_INT(size) = length;
    JPEG_TRY(code, jpeg_send_bits(encoder, codes[JPEG_INT(prefix)].code,
                                  codes[JPEG_INT(size)].length));
    if (length) {
        if (value < 0) {
            --value;
        }
        JPEG_TRY(amplitude.status, jpeg_send_bits(encoder, value, length));
    }
    return 0;
}

int jpeg_send_ac(JpegEncoder *encoder, short value, HuffmanCode *codes, int run)
{
    int status = 0;
    short length = jpeg_magnitude(value);
    short index;
    JpegSlot prefix, size, code;
    JpegLastResult amplitude;

#ifdef NONMATCHING
    if (run < 0 || run > JPEG_MAX_RUN || length < 0 || length > 15) {
        return -1;
    }
#endif
    index = length + (run << 4);

    JPEG_INT(prefix) = index;
    JPEG_INT(size) = index;
    JPEG_TRY(code, jpeg_send_bits(encoder, codes[JPEG_INT(prefix)].code,
                                  codes[JPEG_INT(size)].length));
    if (length) {
        if (value < 0) {
            --value;
        }
        JPEG_TRY(amplitude.status, jpeg_send_bits(encoder, value, length));
    }
    return 0;
}

#define OUTPUT_BYTE(slot) (*(unsigned char *)JPEG_ADDRESS(slot))
#define BIT_COUNT(slot) (((JpegEncoder *)JPEG_ADDRESS(slot))->bit_count)

int jpeg_send_bits(JpegEncoder *encoder, short bits, short count)
{
    unsigned char *data;
    int i;
    JpegSlot set, clear, current, stuffed, written;

#ifdef NONMATCHING
    if (count < 0 || count > JPEG_CODE_BITS) {
        return -1;
    }
#endif
    for (i = 0; i < count; ++i) {
        int byte = encoder->bit_count >> 3;
        int bit = encoder->bit_count & 7;
        data = encoder->options.work;
        if (bits & (1U << (count - 1 - i))) {
            JPEG_ADDRESS(set) = (char *)data + byte;
            OUTPUT_BYTE(set) = (OUTPUT_BYTE(set) & 0xff) | (0x80 >> bit);
        } else {
            JPEG_ADDRESS(clear) = (char *)data + byte;
            OUTPUT_BYTE(clear) = (OUTPUT_BYTE(clear) & 0xff) & ~(0x80 >> bit);
        }
        JPEG_ADDRESS(current) = (char *)encoder;
        BIT_COUNT(current) = BIT_COUNT(current) + 1;
        if (bit == 7 && data[byte] == JPEG_PREFIX) {
#ifdef NONMATCHING
            if ((unsigned)(byte + 1) >= encoder->options.size) {
                int status = 0;
                unsigned char zero = 0;
                JPEG_TRY(written, jpeg_write_data(encoder, data, byte + 1));
                encoder->bit_count = 0;
                JPEG_TRY(written, jpeg_write_data(encoder, &zero, 1));
                continue;
            }
#endif
            ++byte;
            data[byte] = 0;
            JPEG_ADDRESS(stuffed) = (char *)encoder;
            BIT_COUNT(stuffed) = BIT_COUNT(stuffed) + 8;
        }
        if (!(encoder->bit_count & 7)) {
            unsigned size = (encoder->bit_count + 7) >> 3;
            if (size >= encoder->options.size) {
                int status = 0;
                JPEG_TRY(written, jpeg_write_data(encoder, data, size));
                encoder->bit_count = 0;
            }
        }
    }
    return 0;
}
