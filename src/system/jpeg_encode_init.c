#pragma optimization_level 0
#include "system/jpeg_codec.h"

int jpeg_encoder_init(JpegEncoder *encoder, EncodeOptions *options)
{
    if (options->input.read) {
#ifndef NONMATCHING
        unsigned *src, *dst;
        unsigned i;
#endif
        if (options->size < JPEG_MIN_WORK) {
            return JPEG_INVALID_ARGUMENT;
        }
        switch (options->input.mode) {
        case JPEG_420:
            encoder->block_width = JPEG_TILE_SIDE;
            encoder->block_height = JPEG_TILE_SIDE;
            break;
        case JPEG_422:
            encoder->block_width = JPEG_TILE_SIDE;
            encoder->block_height = JPEG_BLOCK_SIDE;
            break;
        case JPEG_440:
            encoder->block_width = JPEG_BLOCK_SIDE;
            encoder->block_height = JPEG_TILE_SIDE;
            break;
        case JPEG_444:
            encoder->block_width = JPEG_BLOCK_SIDE;
            encoder->block_height = JPEG_BLOCK_SIDE;
            break;
        default:
            return JPEG_UNSUPPORTED;
        }
#ifdef NONMATCHING
        encoder->options = *options;
#else
        src = (unsigned *)options;
        dst = (unsigned *)encoder;
        for (i = 0; i < sizeof(EncodeOptions) / sizeof(unsigned); ++i) {
            volatile unsigned to = i, from = i;
            dst[to] = src[from];
        }
#endif
        encoder->options.size -= JPEG_WORK_MARGIN;
        return 0;
    }
    return JPEG_INVALID_ARGUMENT;
}
