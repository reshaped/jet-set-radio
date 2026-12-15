#pragma optimization_level 0
#include "system/jpeg_codec.h"

int jpeg_read_dqt(JpegDecoder *decoder)
{
    if (!decoder->info_only) {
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
            unsigned char type;
#ifdef NONMATCHING
            if (remaining < JPEG_DQT_BYTES) {
                return -1;
            }
#endif
            type = jpeg_byte(decoder);
            if (type & JPEG_DQT_PRECISION) {
                return JPEG_UNSUPPORTED;
            }
            switch (type & JPEG_DQT_NUMBER) {
            case JPEG_QUANT_Y: {
                const unsigned char *order = jpeg_zigzag;
                unsigned count = JPEG_COEFFICIENTS;
                do {
                    jpeg_read_luma_quant[*order++ & 0xff] = jpeg_byte(decoder);
                } while (--count);
                break;
            }
            case JPEG_QUANT_CHROMA: {
                const unsigned char *order = jpeg_zigzag;
                unsigned count = JPEG_COEFFICIENTS;
                do {
                    jpeg_read_chroma_quant[*order++ & 0xff] =
                        jpeg_byte(decoder);
                } while (--count);
                break;
            }
            default:
                return -1;
            }
            remaining -= JPEG_DQT_BYTES;
        }
        return 0;
    }
    return jpeg_skip_segment(decoder);
}
