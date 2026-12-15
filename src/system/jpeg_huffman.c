#pragma optimization_level 0
#include "system/jpeg_codec.h"

#define CHECK(expr)                                                            \
    if ((status = (expr)) < 0)                                                 \
    return status

/* write codes, the HuffmanCodes of symbol_count symbols, in a DHT segment of
 * their own. id is the byte that names the table */
#define WRITE_TABLE(id, codes, symbol_count)                                   \
    table = (HuffmanCode *)(codes);                                            \
    if (table) {                                                               \
        unsigned char header[JPEG_SEGMENT_HEADER];                             \
        int count;                                                             \
        buffer[0] = id;                                                        \
        count = jpeg_huffman_entries(table, buffer + 1,                        \
                                     buffer + JPEG_DHT_HEADER, symbol_count);  \
        jpeg_store_word(encoder, header, JPEG_DHT);                            \
        jpeg_store_word(encoder, header + JPEG_MARKER_BYTES,                   \
                        count + JPEG_DHT_HEADER + JPEG_LENGTH_BYTES);          \
        CHECK(jpeg_write_data(encoder, header, JPEG_SEGMENT_HEADER));          \
        CHECK(jpeg_write_data(encoder, buffer, JPEG_DHT_HEADER));              \
        CHECK(jpeg_write_data(encoder, buffer + JPEG_DHT_HEADER, count));      \
    }

int jpeg_write_huffman(JpegEncoder *encoder)
{
    unsigned char buffer[JPEG_DHT_HEADER + JPEG_AC_SYMBOLS];
    HuffmanCode *table;
    int status = 0;
    WRITE_TABLE(JPEG_DHT_Y_DC, jpeg_luma_dc, JPEG_DC_SYMBOLS)
    WRITE_TABLE(JPEG_DHT_CHROMA_DC, jpeg_chroma_dc, JPEG_DC_SYMBOLS)
    WRITE_TABLE(JPEG_DHT_Y_AC, jpeg_luma_ac, JPEG_AC_SYMBOLS)
    WRITE_TABLE(JPEG_DHT_CHROMA_AC, jpeg_chroma_ac, JPEG_AC_SYMBOLS)
    return 0;
}
