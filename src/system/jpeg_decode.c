#ifdef __MWERKS__
#pragma optimization_level 0
#pragma optimize_for_size off
#endif
#include "system/jpeg_codec.h"

#define CHECK(call)                                                            \
    if ((status = (call)) < 0) {                                               \
        return status;                                                         \
    }

/* READ_COMPONENT reads channel's blocks that sampling selects, as
 * JPEG_COMPONENT (jpeg_components.h) does. a negative status returns from
 * jpeg_decode */
#define READ_BLOCK(index, channel)                                             \
    CHECK(jpeg_read_coefficients(decoder, jpeg_blocks[index], channel))

#define READ_COMPONENT(sampling, first, channel)                               \
    switch (sampling) {                                                        \
    case JPEG_420: {                                                           \
        int i;                                                                 \
        for (i = (first); i <= (first) + 3; ++i) {                             \
            READ_BLOCK(i, channel);                                            \
        }                                                                      \
        break;                                                                 \
    }                                                                          \
    case JPEG_422:                                                             \
        READ_BLOCK(first, channel);                                            \
        READ_BLOCK((first) + 1, channel);                                      \
        break;                                                                 \
    case JPEG_440:                                                             \
        READ_BLOCK(first, channel);                                            \
        READ_BLOCK((first) + 2, channel);                                      \
        break;                                                                 \
    case JPEG_444:                                                             \
        READ_BLOCK(first, channel);                                            \
        break;                                                                 \
    }

int jpeg_decode(JpegDecoder *decoder)
{
    JpegInfo info;
    JpegBlock block;
    unsigned count;
    register int status;
    unsigned short marker = 38;
    unsigned char lead;
    do {
        count = 0;
        while ((lead = jpeg_byte(decoder)) != JPEG_PREFIX) {
            if (++count > JPEG_SEARCH_LIMIT) {
                return -1;
            }
        }
        status = 0;
#ifdef NONMATCHING
        {
            unsigned char code;
            do {
                code = jpeg_byte(decoder);
            } while (code == JPEG_PREFIX);
            marker = (unsigned short)((lead << 8) | code);
        }
#else
        marker = (lead << 8) | jpeg_byte(decoder);
#endif
        switch (marker) {
        /* the decoder takes only baseline frames. these markers belong to
         * the other coding processes */
        case JPEG_TEM:
        case JPEG_SOF1:
        case JPEG_SOF2:
        case JPEG_SOF3:
        case JPEG_SOF5:
        case JPEG_SOF6:
        case JPEG_SOF7:
        case JPEG_SOF9:
        case JPEG_SOF10:
        case JPEG_SOF11:
        case JPEG_DAC:
        case JPEG_SOF13:
        case JPEG_SOF14:
        case JPEG_SOF15:
            return JPEG_UNSUPPORTED;
        case JPEG_COM:
            CHECK(jpeg_skip_marker(decoder));
            break;
        case JPEG_DRI:
            CHECK(jpeg_read_dri(decoder));
            break;
        case JPEG_SOF0:
            CHECK(jpeg_read_sof(decoder));
            if (decoder->options.input.info) {
                info.width = decoder->width;
                info.height = decoder->height;
                info.y_sampling = decoder->y_sampling;
                CHECK(decoder->options.input.info(
                    &info, decoder->options.input.context));
                if (decoder->info_only) {
                    return status;
                }
            }
            break;
        case JPEG_DQT:
            CHECK(jpeg_read_dqt(decoder));
            break;
        case JPEG_DHT:
            CHECK(jpeg_read_dht(decoder));
            break;
        case JPEG_SOS: {
            unsigned x, y;
            CHECK(jpeg_read_sos(decoder));
#ifdef NONMATCHING
            if (!decoder->block_width || !decoder->block_height) {
                return -1;
            }
#endif
            CHECK(jpeg_begin_scan(decoder));
            block.width = decoder->width;
            block.height = decoder->height;
            block.block_width = decoder->block_width;
            block.block_height = decoder->block_height;
            block.x = 0;
            block.y = 0;
            block.pixels = jpeg_pixels;

            for (y = 0; y < decoder->height; y += decoder->block_height) {
                for (x = 0; x < decoder->width; x += decoder->block_width) {
                    READ_COMPONENT(decoder->y_sampling, JPEG_Y_BASE, JPEG_Y)
                    READ_COMPONENT(decoder->cb_sampling, JPEG_CB_BASE, JPEG_CB)
                    READ_COMPONENT(decoder->cr_sampling, JPEG_CR_BASE, JPEG_CR)
                    if (decoder->restart_interval &&
                        (int)(++decoder->interval_count) >=
                            (int)decoder->restart_interval) {
                        decoder->dc[JPEG_Y] = decoder->dc[JPEG_CB] =
                            decoder->dc[JPEG_CR] = 0;
                        decoder->interval_count = 0;
                        /* the refill dropped the restart marker, so skip
                         * the interval's padding to the next whole byte */
                        decoder->bit_position =
                            (decoder->bit_position + 7) & ~7;
                    }
                    jpeg_dequantize(decoder);
                    jpeg_inverse_dct(decoder);
                    jpeg_upsample(decoder);
                    jpeg_to_rgb(decoder, decoder->block_width,
                                decoder->block_height);
                    if (decoder->options.input.write) {
                        block.x = x;
                        block.y = y;
                        CHECK(decoder->options.input.write(
                            &block, decoder->options.input.context));
                    }
                }
            }
            CHECK(jpeg_end_scan(decoder));
            return 0;
        }
        default:
            CHECK(jpeg_skip_segment(decoder));
            break;
        case JPEG_SOI:
        case JPEG_EOI:
            break;
        }

        status = marker;
    } while (status != JPEG_EOI);
    return 0;
}
