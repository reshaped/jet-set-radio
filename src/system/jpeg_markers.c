#pragma optimization_level 0
#include "system/jpeg_codec.h"

int jpeg_write_data(JpegEncoder *encoder, void *data, int size)
{
    if (encoder->options.input.write) {
        return encoder->options.input.write(data, size,
                                            encoder->options.input.context);
    }
    return 1;
}

int jpeg_start_marker(JpegEncoder *encoder)
{
    return jpeg_write_data(encoder, jpeg_marker(encoder, JPEG_SOI),
                           JPEG_MARKER_BYTES);
}

unsigned char *jpeg_marker(JpegEncoder *encoder, int marker)
{
    static unsigned char bytes[JPEG_MARKER_BYTES] = {0};
    bytes[0] = marker >> 8;
    bytes[1] = marker & 0xff;
    return bytes;
}

int jpeg_write_comment(JpegEncoder *encoder)
{
    static char *comment;
    static signed char initialized;
    unsigned char header[JPEG_SEGMENT_HEADER];
    char *text;
    int size;

    if (!initialized) {
        comment = jpeg_comment;
        initialized = 1;
    }
    text = comment;
    size = 0;
    while (*text) {
        ++text;
        ++size;
    }
    if (size) {
        int status;
        /* size counts the text's NUL, which goes out with it */
        ++size;
        jpeg_store_word(encoder, header, JPEG_COM);
#ifdef NONMATCHING
        jpeg_store_word(encoder, header + JPEG_MARKER_BYTES,
                        size + JPEG_LENGTH_BYTES);
#else
        /* @bug the length leaves out its own two bytes. a reader that skips
         * the segment by it stops two bytes before the text ends */
        jpeg_store_word(encoder, header + JPEG_MARKER_BYTES, size);
#endif
        status = 0;
        if ((status = jpeg_write_data(encoder, header, JPEG_SEGMENT_HEADER)) <
            0) {
            return status;
        }
        if ((status = jpeg_write_data(encoder, comment, size)) < 0) {
            return status;
        }
        return 0;
    }
    return 0;
}

unsigned char *jpeg_store_word(JpegEncoder *encoder, unsigned char *bytes,
                               int word)
{
    bytes[0] = word >> 8;
    bytes[1] = word & 0xff;
    return bytes;
}

#define CHECK(expr)                                                            \
    if ((status = (expr)) < 0)                                                 \
    return status

/* write values, a table of quantizers, in a DQT segment of their own. index
 * is the byte that names the table, whose precision of 0 gives each quantizer
 * a byte */
#define QUANT(index, values)                                                   \
    jpeg_store_word(encoder, buffer, JPEG_DQT);                                \
    jpeg_store_word(encoder, buffer + JPEG_MARKER_BYTES,                       \
                    JPEG_DQT_BYTES + JPEG_LENGTH_BYTES);                       \
    CHECK(jpeg_write_data(encoder, buffer, JPEG_SEGMENT_HEADER));              \
    table = (unsigned char *)(values);                                         \
    if (table) {                                                               \
        unsigned char *out = buffer;                                           \
        int i;                                                                 \
        *out++ = index;                                                        \
        for (i = 0; i < JPEG_COEFFICIENTS; ++i)                                \
            *out++ = table[jpeg_zigzag[i]];                                    \
        CHECK(jpeg_write_data(encoder, buffer, JPEG_DQT_BYTES));               \
    } else                                                                     \
        return JPEG_UNSUPPORTED

int jpeg_write_quant(JpegEncoder *encoder)
{
    unsigned char buffer[JPEG_DQT_BYTES];
    unsigned char *table;
    int status = 0;
    QUANT(JPEG_QUANT_Y, jpeg_luma_quant);
    QUANT(JPEG_QUANT_CHROMA, jpeg_chroma_quant);
    return 0;
}

int jpeg_huffman_entries(HuffmanCode *table, unsigned char *counts,
                         unsigned char *symbols, int symbol_count)
{
    int total = 0;
    int length;
    for (length = 1; length <= JPEG_CODE_BITS; ++length) {
        HuffmanCode *p = table;
        int count = 0;
        int i;
        for (i = 0; i < symbol_count; ++i) {
            if (p->length == length) {
                *symbols++ = i;
                ++count;
                ++total;
            }
            ++p;
        }
        counts[length - 1] = count;
    }
    return total;
}
