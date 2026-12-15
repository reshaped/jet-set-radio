#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_spill.h"

typedef struct {
    unsigned short pad;
    JpegSlot index;
} DhtLastIndex;

int jpeg_read_dht(JpegDecoder *decoder)
{
    if (!decoder->info_only) {
        unsigned char counts[JPEG_CODE_BITS];
#ifdef NONMATCHING
        unsigned raw_len = jpeg_word(decoder) & 0xffff;
        unsigned remaining;
        if (raw_len < JPEG_LENGTH_BYTES) {
            return -1;
        }
        remaining = raw_len - JPEG_LENGTH_BYTES;
#else
        unsigned remaining = (jpeg_word(decoder) & 0xffff) - JPEG_LENGTH_BYTES;
#endif
        while (remaining) {
            unsigned size;
            JpegSlot clear_code, clear_length, set_code;
            DhtLastIndex set_length;
            unsigned char symbol;
            HuffmanCode *table = 0;
            unsigned code, i, j;
            unsigned char *count;

#ifdef NONMATCHING
            if (remaining < JPEG_DHT_HEADER) {
                return -1;
            }
#endif
            size = 0;
            switch (jpeg_byte(decoder)) {
            case JPEG_DHT_Y_DC:
                table = jpeg_read_luma_dc;
                size = JPEG_DC_SYMBOLS;
                break;
            case JPEG_DHT_CHROMA_DC:
                table = jpeg_read_chroma_dc;
                size = JPEG_DC_SYMBOLS;
                break;
            case JPEG_DHT_Y_AC:
                table = jpeg_read_luma_ac;
                size = JPEG_AC_SYMBOLS;
                break;
            case JPEG_DHT_CHROMA_AC:
                table = jpeg_read_chroma_ac;
                size = JPEG_AC_SYMBOLS;
                break;
            default:
                return -1;
            }

            for (i = 0; i < size; ++i) {
                JPEG_INDEX(clear_code) = i;
                table[JPEG_INDEX(clear_code)].code = 0;
                JPEG_INDEX(clear_length) = i;
                table[JPEG_INDEX(clear_length)].length = 0;
            }
            for (i = 0; i < JPEG_CODE_BITS; ++i) {
                counts[i] = jpeg_byte(decoder);
            }
#ifdef NONMATCHING
            {
                unsigned total = 0;
                for (i = 0; i < JPEG_CODE_BITS; ++i) {
                    total += counts[i];
                }
                if (remaining < JPEG_DHT_HEADER + total) {
                    return -1;
                }
            }
#endif
            code = 0;
            count = counts;
            for (i = 0; i < JPEG_CODE_BITS; ++i) {
                if (*count & 0xff) {
                    for (j = 0; j < (*count & 0xff); ++j) {
                        symbol = jpeg_byte(decoder);
#ifdef NONMATCHING
                        if (symbol >= size || code >= (1U << (i + 1))) {
                            return -1;
                        }
#endif
                        JPEG_INDEX(set_code) = symbol;
                        table[JPEG_INDEX(set_code)].code = code;
                        JPEG_INDEX(set_length.index) = symbol;
                        table[JPEG_INDEX(set_length.index)].length = i + 1;
                        ++code;
                    }
                    code <<= 1;
                    remaining -= *count & 0xff;
                } else {
                    code <<= 1;
                }
                ++count;
            }
            remaining -= JPEG_DHT_HEADER;
        }
        return 0;
    }
    return jpeg_skip_segment(decoder);
}
