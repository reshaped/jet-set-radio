#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_spill.h"
#include "system/member_offset.h"

#define CHECK(slot, call)                                                      \
    {                                                                          \
        JPEG_INT(slot) = (call);                                               \
        status = JPEG_INT(slot);                                               \
        if (JPEG_INT(slot) < 0)                                                \
            return status;                                                     \
    }

int jpeg_encode(JpegEncoder *encoder)
{
    JpegBlock block;
    JpegSlot read_status, index, luma, left, right, top, bottom, single, cb, cr;
    int status = 0;
    unsigned x, y;
    int i;
    unsigned size;

    block.width = encoder->options.input.width;
    block.height = encoder->options.input.height;
    block.block_width = encoder->block_width;
    block.block_height = encoder->block_height;
    block.x = 0;
    block.y = 0;
    block.pixels = jpeg_pixels;
    for (y = 0; y < encoder->options.input.height; y += encoder->block_height) {
        for (x = 0; x < encoder->options.input.width;
             x += encoder->block_width) {
            block.x = x;
            block.y = y;
            CHECK(read_status, encoder->options.input.read(
                                   &block, encoder->options.input.context));
            jpeg_rgb_to_ycbcr(encoder, encoder->block_width,
                              encoder->block_height);
            jpeg_downsample(encoder, encoder->options.input.mode);
            jpeg_fdct(encoder, encoder->options.input.mode);
            jpeg_quantize(encoder, encoder->options.input.mode);
            switch (encoder->options.input.mode) {
            case JPEG_420:
                for (i = 0; i <= 3; ++i) {
                    JPEG_INT(index) = i;
                    CHECK(luma, jpeg_encode_block(encoder,
                                                  jpeg_blocks[JPEG_INT(index)],
                                                  JPEG_Y));
                }
                break;
            case JPEG_422:
                CHECK(left, jpeg_encode_block(encoder, jpeg_blocks[JPEG_Y_BASE],
                                              JPEG_Y));
                CHECK(right,
                      jpeg_encode_block(encoder, jpeg_blocks[1], JPEG_Y));
                break;
            case JPEG_440:
                CHECK(top, jpeg_encode_block(encoder, jpeg_blocks[JPEG_Y_BASE],
                                             JPEG_Y));
                CHECK(bottom,
                      jpeg_encode_block(encoder, jpeg_blocks[2], JPEG_Y));
                break;
            case JPEG_444:
                CHECK(single, jpeg_encode_block(
                                  encoder, jpeg_blocks[JPEG_Y_BASE], JPEG_Y));
                break;
            }
            CHECK(cb, jpeg_encode_block(encoder, jpeg_blocks[JPEG_CB_BASE],
                                        JPEG_CB));
            CHECK(cr, jpeg_encode_block(encoder, jpeg_blocks[JPEG_CR_BASE],
                                        JPEG_CR));
        }
    }
#ifdef NONMATCHING
    /* the port pads the final byte with ones, as JPEG does, and escapes a
     * resulting 0xff */
    if (encoder->bit_count & 7) {
        unsigned char *data = encoder->options.work;
        unsigned byte = encoder->bit_count >> 3;
        unsigned pad = 8 - (encoder->bit_count & 7);
        data[byte] |= (unsigned char)((1U << pad) - 1U);
        encoder->bit_count += pad;
        if (data[byte] == JPEG_PREFIX) {
            if (byte + 1 >= encoder->options.size) {
                unsigned char zero = 0;
                status = jpeg_write_data(encoder, data, (int)(byte + 1));
                if (status < 0) {
                    return status;
                }
                encoder->bit_count = 0;
                return jpeg_write_data(encoder, &zero, 1);
            }
            data[byte + 1] = 0;
            encoder->bit_count += 8;
        }
    }
    size = encoder->bit_count >> 3;
    if (!size) {
        return 1;
    }
    return jpeg_write_data(encoder, encoder->options.work, size);
#else
    /* @bug the last byte's unused low bits keep what the buffer held, where
     * JPEG pads with 1 bits */
    size = (encoder->bit_count + 7) >> 3;
    return jpeg_write_data(encoder, encoder->options.work, size);
#endif
}

/* encoder->dc[component], reached through slot, a JpegSlot (jpeg_spill.h).
 * slot holds (char *)encoder + component * sizeof(short) */
#define PREDICTOR(slot)                                                        \
    (*(short *)(JPEG_ADDRESS(slot) + MEMBER_OFFSET(JpegEncoder, dc)))

int jpeg_encode_block(JpegEncoder *encoder, short *block, int component)
{
    HuffmanCode *dc, *ac;
    JpegSlot channel, predictor, predictor_channel, dc_status, position, sample,
        eob, skip;
    struct {
        unsigned short pad;
        JpegSlot status;
    } last_ac;
    int status, i, run;
    short delta;

    switch (component) {
    case JPEG_Y:
        dc = jpeg_luma_dc;
        ac = jpeg_luma_ac[0];
        break;
    case JPEG_CB:
    case JPEG_CR:
        dc = jpeg_chroma_dc;
        ac = jpeg_chroma_ac[0];
        break;
#ifdef NONMATCHING
    default:
        return -1;
#endif
    }

    status = 0;
    JPEG_INT(channel) = component;
    delta = block[0] - encoder->dc[JPEG_INT(channel)];
    JPEG_INT(predictor_channel) = component;
    JPEG_ADDRESS(predictor) =
        (char *)encoder + JPEG_INT(predictor_channel) * sizeof(short);
    PREDICTOR(predictor) = PREDICTOR(predictor) + delta;
    CHECK(dc_status, jpeg_send_dc(encoder, delta, dc));

    i = 1;
    run = 0;
    for (;;) {
        short value;
        JPEG_INT(position) = i;
        i = JPEG_INT(position) + 1;
        JPEG_INT(sample) = jpeg_zigzag[JPEG_INT(position)];
        value = block[JPEG_INT(sample)];
        if (!value) {
            if (i >= JPEG_COEFFICIENTS) {
                CHECK(eob, jpeg_send_ac(encoder, 0, ac, 0));
                break;
            }
            ++run;
            continue;
        }
        while (run > JPEG_MAX_RUN) {
            CHECK(skip, jpeg_send_ac(encoder, 0, ac, JPEG_MAX_RUN));
            run -= JPEG_MAX_RUN + 1;
        }
        CHECK(last_ac.status, jpeg_send_ac(encoder, value, ac, run));
        if (i >= JPEG_COEFFICIENTS) {
            break;
        }
        run = 0;
    }
    return 0;
}
