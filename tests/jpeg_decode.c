#include <assert.h>
#include <string.h>
#include "system/jpeg_codec.h"

/* the bits a block takes in a scan of zero bits. a luma block takes a DC
 * code, one amplitude bit and an end-of-block code. a chroma block takes no
 * amplitude bit */
#define LUMA_BLOCK_BITS 3
#define CHROMA_BLOCK_BITS 2

/* the callbacks count their calls in infos and writes. fail_at picks the
 * call that fails: 0 for info, n for the nth write and -1 for none. info
 * returns info_result unless it fails */
typedef struct {
    int infos, writes, fail_at, info_result;
} Output;

static int info(JpegInfo *frame, void *context)
{
    Output *out = context;
    assert(frame->width == 9 && frame->height == 9 &&
           frame->y_sampling == JPEG_444);
    ++out->infos;
    return out->fail_at == 0 ? -5 : out->info_result;
}

static int write_block(JpegBlock *block, void *context)
{
    Output *out = context;
    unsigned i, tile = out->writes++;
    assert(out->infos == 1 && tile < 4);
    assert(block->width == 9 && block->height == 9);
    assert(block->block_width == JPEG_BLOCK_SIDE &&
           block->block_height == JPEG_BLOCK_SIDE);
    assert(block->x == JPEG_BLOCK_SIDE * (tile % 2) &&
           block->y == JPEG_BLOCK_SIDE * (tile / 2));
    for (i = 0; i < 64; ++i) {
        assert(block->pixels[i] == (tile % 2 ? 0x7e7e7e : 0x828282));
    }
    return out->writes == out->fail_at ? -7 : 0;
}

/* write SOI, an APP1 and a COM for the decoder to skip, then the tables.
 * every quantizer entry is 16. each Huffman table holds a single 1-bit code.
 * the code is DC category 1 for luma and 0 for chroma, and end-of-block for
 * AC */
static unsigned char *tables(unsigned char *data)
{
    static const unsigned char header[] = {0xff, 0xd8, 0xff, 0xe1, 0,  4,
                                           1,    2,    0xff, 0xfe, 0,  3,
                                           'A',  0xff, 0xdb, 0,    132};
    unsigned char *p = data;
    int i;
    memcpy(p, header, sizeof(header));
    p += sizeof(header);
    for (i = 0; i < 2; ++i) {
        *p++ = i;
        memset(p, 16, 64);
        p += 64;
    }
    *p++ = 0xff;
    *p++ = 0xc4;
    *p++ = 0;
    *p++ = 74;
    for (i = 0; i < 4; ++i) {
        *p++ = (i / 2) * 16 + i % 2;
        *p++ = 1;
        memset(p, 0, 15);
        p += 15;
        *p++ = i == 0;
    }
    return p;
}

/* write a 9 by 9 image of four 8 by 8 tiles, with a restart marker between
 * tiles. the luma DC difference alternates +1 and -1, and chroma and AC are
 * 0. a restart clears the predictors, so the tiles alternate between grays
 * 0x82 and 0x7e. those are 128 + 2 and 128 - 2 */
static unsigned char *image(unsigned char *data)
{
    static const unsigned char scan[] = {
        0xff, 0xdd, 0,    4,    0,    1,    0xff, 0xc0, 0,    17,   8,
        0,    9,    0,    9,    3,    1,    0x11, 0,    2,    0x11, 1,
        3,    0x11, 1,    0xff, 0xda, 0,    12,   3,    1,    0,    2,
        0x11, 3,    0x11, 0,    63,   0,    0x41, 0xff, 0xd0, 0x01, 0xff,
        0xd1, 0x41, 0xff, 0xd2, 0x01, 0xff, 0xd9};
    unsigned char *p = tables(data);
    memcpy(p, scan, sizeof(scan));
    return p + sizeof(scan);
}

/* decode an 8 by 8 image from a scan of zero bits. each luma block lowers
 * the DC predictor by 1, and each chroma block leaves its predictor at 0. y,
 * cb and cr are sampling factors, columns in the high nibble and rows in the
 * low. interval is the restart interval, 0 for none */
static void check_sampling(unsigned char y, unsigned char cb, unsigned char cr,
                           unsigned char interval)
{
    unsigned char data[300], work[256] = {0};
    const unsigned char scan[] = {
        0xff, 0xdd, 0,    4, 0,  interval, 0xff, 0xc0, 0,   17,   8, 0,
        8,    0,    8,    3, 1,  y,        0,    2,    cb,  1,    3, cr,
        1,    0xff, 0xda, 0, 12, 3,        1,    0,    2,   0x11, 3, 0x11,
        0,    63,   0,    0, 0,  0,        0,    0xff, 0xd9};
    unsigned char *p = tables(data);
    JpegDecoder decoder = {0};
    unsigned columns = y >> 4, rows = y & 15;
    unsigned luma = columns * rows;
    unsigned chroma = (cb >> 4) * (cb & 15) + (cr >> 4) * (cr & 15);
    unsigned end_bit =
        JPEG_REWIND_BITS + LUMA_BLOCK_BITS * luma + CHROMA_BLOCK_BITS * chroma;
    unsigned x, row;

    memcpy(p, scan, sizeof(scan));
    decoder.options.work = work;
    decoder.options.size = sizeof(work);
    decoder.cursor = data;
    assert(jpeg_decode(&decoder) == 0);
    assert(decoder.cursor == p + sizeof(scan));
    assert(decoder.block_width == JPEG_BLOCK_SIDE * columns &&
           decoder.block_height == JPEG_BLOCK_SIDE * rows);
    assert(decoder.interval_count == (interval == 2));
    assert(decoder.dc[JPEG_Y] == (interval == 1 ? 0 : -(int)luma));
    if (interval == 1) {
        end_bit = (end_bit + 7) & ~7U;
    }
    assert(decoder.bit_position == end_bit);
    for (row = 0; row < decoder.block_height; ++row) {
        for (x = 0; x < decoder.block_width; ++x) {
            unsigned block = (row / 8) * columns + x / 8;
            /* block b leaves the predictor at -(b + 1). a DC unit under a
             * quantizer of 16 moves each pixel by 2 */
            unsigned gray = 128 - 2 * (block + 1);
            assert(jpeg_pixels[row * decoder.block_width + x] ==
                   gray * 0x010101);
        }
    }
}

static void check_components(void)
{
    const unsigned char factors[] = {0x22, 0x21, 0x12, 0x11};
    unsigned y, cb, cr, interval;

    for (y = 0; y < 4; ++y) {
        for (cb = 0; cb < 4; ++cb) {
            for (cr = 0; cr < 4; ++cr) {
                for (interval = 0; interval <= 2; ++interval) {
                    check_sampling(factors[y], factors[cb], factors[cr],
                                   interval);
                }
            }
        }
    }
}

int main(void)
{
    unsigned char data[300], work[256] = {0};
    unsigned char *end = image(data);
    unsigned char unsupported[] = {0xff, 0xc2};
    unsigned char empty[] = {0xff, 0xd8, 0xff, 0xd9};
    JpegDecoder decoder = {0};
    Output out = {0, 0, -1, 0};

    decoder.options.work = work;
    decoder.options.size = sizeof(work);
    decoder.options.input.context = &out;
    decoder.options.input.info = info;
    /* a metadata read returns after the frame header, leaving the cursor at
     * SOS */
    decoder.info_only = 1;
    decoder.cursor = data;
    assert(jpeg_decode(&decoder) == 0);
    assert(out.infos == 1 && out.writes == 0 && decoder.cursor[1] == 0xda);

    decoder.options.input.write = write_block;
    decoder.info_only = 0;
    out.infos = 0;
    decoder.cursor = data;
    assert(jpeg_decode(&decoder) == 0);
    assert(out.infos == 1 && out.writes == 4 && decoder.cursor == end);
    assert(decoder.interval_count == 0 && decoder.dc[JPEG_Y] == 0);

    out = (Output){0, 0, 0, 0};
    decoder.cursor = data;
    assert(jpeg_decode(&decoder) == -5 && out.infos == 1 && out.writes == 0);
    out = (Output){0, 0, 2, 0};
    decoder.cursor = data;
    assert(jpeg_decode(&decoder) == -7 && out.infos == 1 && out.writes == 2);

    decoder.cursor = unsupported;
    assert(jpeg_decode(&decoder) == JPEG_UNSUPPORTED);
    decoder.cursor = empty;
    assert(jpeg_decode(&decoder) == 0 &&
           decoder.cursor == empty + sizeof(empty));

    /* a positive info result passes as a status. a metadata read returns it
     * at once, and a full decode goes on to the end */
    out = (Output){0, 0, -1, 7};
    decoder.info_only = 1;
    decoder.cursor = data;
    assert(jpeg_decode(&decoder) == 7 && out.infos == 1);
    assert(decoder.cursor[0] == 0xff && decoder.cursor[1] == 0xda);
    out.infos = 0;
    decoder.info_only = 0;
    decoder.cursor = data;
    assert(jpeg_decode(&decoder) == 0 && out.infos == 1 && out.writes == 4);
    assert(decoder.cursor == end);
    check_components();
    return 0;
}
