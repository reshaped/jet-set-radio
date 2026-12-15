#include <assert.h>
#include <string.h>
#include "system/jpeg_codec.h"

int jpeg_send_bits(JpegEncoder *encoder, short bits, short count);
int jpeg_encode_block(JpegEncoder *encoder, short *block, int component);

/* zigzag position 3 lands at row 2 and column 0, index 16 of the block's
 * 8-wide rows */
#define AC_INDEX 16

/* these four blocks encode to expected, the scan jpeg_coeff.c decodes */
static void check_scan(void)
{
    static const unsigned char expected[] = {0x7f, 0x34, 0xca, 0x43, 0x00};
    unsigned char scan[16] = {0};
    JpegEncoder encoder = {0};
    short block[JPEG_COEFFICIENTS] = {0};

    encoder.options.work = scan;
    encoder.options.size = sizeof(scan);
    encoder.dc[JPEG_Y] = 7;
    encoder.dc[JPEG_CB] = -10;
    encoder.dc[JPEG_CR] = 21;
    block[0] = 10;
    block[AC_INDEX] = 1;
    assert(jpeg_encode_block(&encoder, block, JPEG_Y) == 0);
    block[0] = 7;
    block[AC_INDEX] = 0;
    assert(jpeg_encode_block(&encoder, block, JPEG_Y) == 0);
    block[0] = -11;
    assert(jpeg_encode_block(&encoder, block, JPEG_CB) == 0);
    block[0] = 22;
    assert(jpeg_encode_block(&encoder, block, JPEG_CR) == 0);
    assert(encoder.bit_count == 34);
    assert(memcmp(scan, expected, sizeof(expected)) == 0);
}

static void round_trip(int component, int position, int dc, int ac)
{
    unsigned char scan[64] = {0}, work[64] = {0};
    JpegEncoder encoder = {0};
    JpegDecoder decoder = {0};
    short input[JPEG_COEFFICIENTS] = {0}, output[JPEG_COEFFICIENTS];
    unsigned bytes;

    input[0] = dc;
    input[jpeg_zigzag[position]] = ac;
    encoder.options.work = scan;
    encoder.options.size = sizeof(scan);
    assert(jpeg_encode_block(&encoder, input, component) == 0);
    assert(encoder.dc[component] == dc);

    /* end the scan with EOI and load it through jpeg_refill, which drops the
     * zero stuffed after each 0xff. bytes_read counts the stuffed bytes too */
    bytes = (encoder.bit_count + 7) / 8;
    assert(bytes + 2 <= sizeof(scan));
    scan[bytes] = 0xff;
    scan[bytes + 1] = 0xd9;
    decoder.cursor = scan;
    decoder.options.work = work;
    decoder.options.size = sizeof(work);
    assert(jpeg_refill(&decoder) == 0);
    assert(decoder.bytes_read == bytes);
    assert(jpeg_read_coefficients(&decoder, output, component) == 0);
    assert(memcmp(input, output, sizeof(input)) == 0);
}

typedef struct {
    int calls;
    unsigned char bytes[2];
} Writer;

static int write_pair(void *data, int size, void *context)
{
    Writer *writer = context;
    assert(size == 2);
    memcpy(writer->bytes, data, 2);
    return ++writer->calls == 1 ? size : -17;
}

/* a 2-byte work buffer is written out each time it fills. a 0xff byte fills
 * it at once with its stuffed zero. the second write fails, and
 * jpeg_send_bits returns its status with the bits still counted */
static void check_flush(void)
{
    JpegEncoder encoder = {0};
    unsigned char work[2] = {0};
    Writer writer = {0};

    encoder.options.work = work;
    encoder.options.size = sizeof(work);
    encoder.options.input.context = &writer;
    encoder.options.input.write = write_pair;

    assert(jpeg_send_bits(&encoder, 0xff, 8) == 0);
    assert(writer.calls == 1 && encoder.bit_count == 0);
    assert(writer.bytes[0] == 0xff && writer.bytes[1] == 0);
    assert(jpeg_send_bits(&encoder, 2, 2) == 0);
    assert(jpeg_send_bits(&encoder, 0x1555, 14) == -17);
    assert(writer.calls == 2 && encoder.bit_count == 16);
    assert(writer.bytes[0] == 0x95 && writer.bytes[1] == 0x55);
}

int main(void)
{
    int component, position, bits;
    memcpy(jpeg_read_luma_dc, jpeg_luma_dc, sizeof(jpeg_luma_dc));
    memcpy(jpeg_read_chroma_dc, jpeg_chroma_dc, sizeof(jpeg_chroma_dc));
    memcpy(jpeg_read_luma_ac, jpeg_luma_ac, sizeof(jpeg_luma_ac));
    memcpy(jpeg_read_chroma_ac, jpeg_chroma_ac, sizeof(jpeg_chroma_ac));
    check_scan();
    check_flush();

    /* round-trip one AC value at every position, with both signs and each
     * magnitude from 1 to 10 bits. a value at position 17 or later follows
     * 16 zeros or more. the encoder sends each 16 of them as symbol 0xf0 */
    for (component = JPEG_Y; component < JPEG_CHANNELS; ++component) {
        for (position = 1; position < JPEG_COEFFICIENTS; ++position) {
            for (bits = 1; bits <= 10; ++bits) {
                int value = 1 << (bits - 1);
                round_trip(component, position, -2 * value, value);
                round_trip(component, position, 2 * value, -value);
            }
        }
    }
    return 0;
}
