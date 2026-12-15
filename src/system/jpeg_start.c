#pragma optimization_level 0
#include "system/jpeg_codec.h"

int jpeg_decoder_init(JpegDecoder *decoder, DecodeOptions *options)
{
    if (options->input.jpeg && (options->input.info || options->input.write)) {
#ifdef NONMATCHING
        if (options->size < JPEG_MIN_WORK) {
            return JPEG_INVALID_ARGUMENT;
        }
        decoder->options = *options;
#else
        unsigned *src, *dst;
        unsigned i;
        if (options->size < JPEG_MIN_WORK) {
            return JPEG_INVALID_ARGUMENT;
        }
        src = (unsigned *)options;
        dst = (unsigned *)decoder;
        for (i = 0; i < sizeof(DecodeOptions) / sizeof(unsigned); ++i) {
            volatile unsigned to = i, from = i;
            dst[to] = src[from];
        }
#endif
        decoder->options.size -= JPEG_WORK_MARGIN;
        decoder->cursor = options->input.jpeg;
        decoder->restart_interval = 0;
        decoder->interval_count = 0;
        decoder->info_only = !options->input.write;
        return 0;
    }
    return JPEG_INVALID_ARGUMENT;
}

int jpeg_skip_segment(JpegDecoder *decoder)
{
#ifdef NONMATCHING
    unsigned raw_len = jpeg_word(decoder) & 0xffff;
    unsigned count;
    unsigned i = 0;
    if (raw_len < JPEG_LENGTH_BYTES) {
        return -1;
    }
    count = raw_len - JPEG_LENGTH_BYTES;
#else
    unsigned count = (jpeg_word(decoder) & 0xffff) - JPEG_LENGTH_BYTES;
    unsigned i = 0;
#endif
    while (count--) {
        jpeg_byte(decoder);
        if (++i > JPEG_SEARCH_LIMIT) {
            return -1;
        }
    }
    return 0;
}

unsigned char jpeg_byte(JpegDecoder *decoder)
{
    return (*decoder->cursor++ & 0xff);
}

unsigned short jpeg_word(JpegDecoder *decoder)
{
    unsigned char hi, lo;
    hi = *decoder->cursor++;
    hi &= 0xff;
    lo = *decoder->cursor++;
    lo &= 0xff;
    return (hi << 8) | lo;
}

int jpeg_skip_marker(JpegDecoder *decoder)
{
    return jpeg_skip_segment(decoder);
}

int jpeg_read_dri(JpegDecoder *decoder)
{
#ifdef NONMATCHING
    if ((jpeg_word(decoder) & 0xffff) != JPEG_DRI_SIZE) {
        return -1;
    }
#else
    jpeg_word(decoder);
#endif
    decoder->restart_interval = jpeg_word(decoder) & 0xffff;
    return 0;
}
