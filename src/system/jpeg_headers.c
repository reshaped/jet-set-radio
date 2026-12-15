#pragma optimization_level 0
#include "system/jpeg_codec.h"

#define CHECK(expr)                                                            \
    if ((status = (expr)) < 0)                                                 \
    return status

int jpeg_write_sof(JpegEncoder *encoder)
{
    unsigned char buffer[JPEG_SOF_COMPONENTS];
    int status = 0;
    jpeg_store_word(encoder, buffer, JPEG_SOF0);
    jpeg_store_word(encoder, buffer + JPEG_MARKER_BYTES, JPEG_SOF_SIZE);
    CHECK(jpeg_write_data(encoder, buffer, JPEG_SEGMENT_HEADER));
    buffer[0] = JPEG_PRECISION;
    jpeg_store_word(encoder, buffer + 1, encoder->options.input.height);
    jpeg_store_word(encoder, buffer + 3, encoder->options.input.width);
    CHECK(jpeg_write_data(encoder, buffer, JPEG_SOF_FRAME));

    buffer[0] = JPEG_CHANNELS;
    buffer[1] = JPEG_ID_Y;
    buffer[2] = JPEG_GRID_2X2;
    buffer[3] = JPEG_QUANT_Y;
    buffer[4] = JPEG_ID_CB;
    buffer[5] = JPEG_GRID_1X1;
    buffer[6] = JPEG_QUANT_CHROMA;
    buffer[7] = JPEG_ID_CR;
    buffer[8] = JPEG_GRID_1X1;
    buffer[9] = JPEG_QUANT_CHROMA;
    switch (encoder->options.input.mode) {
    case JPEG_420:
        buffer[2] = JPEG_GRID_2X2;
        break;
    case JPEG_422:
        buffer[2] = JPEG_GRID_2X1;
        break;
    case JPEG_440:
        buffer[2] = JPEG_GRID_1X2;
        break;
    case JPEG_444:
        buffer[2] = JPEG_GRID_1X1;
        break;
    default:
        return JPEG_UNSUPPORTED;
    }
    CHECK(jpeg_write_data(encoder, buffer, JPEG_SOF_COMPONENTS));
    return 0;
}

int jpeg_write_sos(JpegEncoder *encoder)
{
    int status = 0;
    unsigned char buffer[8];
    jpeg_store_word(encoder, buffer, JPEG_SOS);
    jpeg_store_word(encoder, buffer + JPEG_MARKER_BYTES, JPEG_SOS_SIZE);
    CHECK(jpeg_write_data(encoder, buffer, JPEG_SEGMENT_HEADER));
    buffer[0] = JPEG_CHANNELS;
    buffer[1] = JPEG_ID_Y;
    buffer[2] = JPEG_SCAN_Y;
    buffer[3] = JPEG_ID_CB;
    buffer[4] = JPEG_SCAN_CHROMA;
    buffer[5] = JPEG_ID_CR;
    buffer[6] = JPEG_SCAN_CHROMA;
    CHECK(jpeg_write_data(encoder, buffer, JPEG_SOS_COMPONENTS));
    buffer[0] = JPEG_SPECTRAL_START;
    buffer[1] = JPEG_COEFFICIENTS - 1;
    buffer[2] = JPEG_APPROXIMATION;
    CHECK(jpeg_write_data(encoder, buffer, JPEG_SOS_SELECTION));
    return 0;
}

int jpeg_end_marker(JpegEncoder *encoder)
{
    return jpeg_write_data(encoder, jpeg_marker(encoder, JPEG_EOI),
                           JPEG_MARKER_BYTES);
}

int jpeg_encoder_write_header(JpegEncoder *encoder)
{
    int status;
    if (encoder->options.input.tables) {
        if (encoder->options.input.tables[JPEG_LUMA_QUANT]) {
            jpeg_copy_bytes(encoder, jpeg_luma_quant[0],
                            encoder->options.input.tables[JPEG_LUMA_QUANT],
                            JPEG_COEFFICIENTS);
        }
        if (encoder->options.input.tables[JPEG_CHROMA_QUANT]) {
            jpeg_copy_bytes(encoder, jpeg_chroma_quant[0],
                            encoder->options.input.tables[JPEG_CHROMA_QUANT],
                            JPEG_COEFFICIENTS);
        }
        if (encoder->options.input.tables[JPEG_LUMA_DC]) {
            jpeg_copy_words(encoder, (short *)jpeg_luma_dc,
                            encoder->options.input.tables[JPEG_LUMA_DC],
                            JPEG_DC_WORDS);
        }
        if (encoder->options.input.tables[JPEG_CHROMA_DC]) {
            jpeg_copy_words(encoder, (short *)jpeg_chroma_dc,
                            encoder->options.input.tables[JPEG_CHROMA_DC],
                            JPEG_DC_WORDS);
        }
        if (encoder->options.input.tables[JPEG_LUMA_AC]) {
            jpeg_copy_words(encoder, (short *)jpeg_luma_ac,
                            encoder->options.input.tables[JPEG_LUMA_AC],
                            JPEG_AC_WORDS);
        }
        if (encoder->options.input.tables[JPEG_CHROMA_AC]) {
            jpeg_copy_words(encoder, (short *)jpeg_chroma_ac,
                            encoder->options.input.tables[JPEG_CHROMA_AC],
                            JPEG_AC_WORDS);
        }
    }
    status = 0;
    CHECK(jpeg_start_marker(encoder));
    CHECK(jpeg_write_comment(encoder));
    CHECK(jpeg_write_quant(encoder));
    CHECK(jpeg_write_huffman(encoder));
    CHECK(jpeg_write_sof(encoder));
    CHECK(jpeg_write_sos(encoder));
    encoder->dc[JPEG_Y] = encoder->dc[JPEG_CB] = encoder->dc[JPEG_CR] = 0;
    encoder->bit_count = 0;
    return 0;
}

int jpeg_encoder_write_end(JpegEncoder *encoder)
{
    return jpeg_end_marker(encoder);
}
