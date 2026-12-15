#include <assert.h>
#include "system/jpeg_codec.h"

int jpeg_encode_block(JpegEncoder *encoder, short *block, int component);

/* one jpeg_send_dc or jpeg_send_ac call, which the stubs record in place of
 * writing bits. run is -1 for a DC value */
typedef struct {
    HuffmanCode *codes;
    int value, run;
} Symbol;

/* the most a scan sends here: four tiles of six blocks, two symbols each */
static Symbol symbols[48];
/* a fail_at of n above 0 fails the nth symbol, and -1 fails the first read.
 * 0 fails nothing */
static int count, reads, writes, fail_at;

static int emit(HuffmanCode *codes, int value, int run)
{
    assert(count < (int)(sizeof symbols / sizeof symbols[0]));
    symbols[count++] = (Symbol){codes, value, run};
    return count == fail_at ? -count : 0;
}

int jpeg_send_dc(JpegEncoder *encoder, short value, HuffmanCode *codes)
{
    assert(encoder);
    return emit(codes, value, -1);
}

int jpeg_send_ac(JpegEncoder *encoder, short value, HuffmanCode *codes, int run)
{
    assert(encoder);
    return emit(codes, value, run);
}

static int read_pixels(JpegBlock *block, void *context)
{
    JpegEncoder *encoder = context;
    unsigned x, y;

    assert(block->width == encoder->options.input.width);
    assert(block->height == encoder->options.input.height);
    assert(block->pixels == jpeg_pixels);
    assert(block->x == reads % 2 * encoder->block_width);
    assert(block->y == reads / 2 * encoder->block_height);
    ++reads;
    if (fail_at == -1) {
        return -99;
    }

    /* each 8 by 8 block is one gray, so it has its own DC and no AC. blue is
     * 1 higher, which keeps Y 0.114 above the gray so it truncates to the
     * gray. Cb and Cr come to 0.5 and -0.081, and both truncate to 0 */
    for (y = 0; y < block->block_height; ++y) {
        for (x = 0; x < block->block_width; ++x) {
            block->pixels[y * block->block_width + x] =
                (128 + 2 * (y / 8) + x / 8) * 0x010101 + 1;
        }
    }
    return 0;
}

static int write_bytes(void *data, int size, void *context)
{
    JpegEncoder *encoder = context;
    assert(data == encoder->options.work && size == 3);
    ++writes;
    return -100;
}

/* encode a scan of four tiles in mode */
static void check_scan(int mode)
{
    /* each mode's quantized luma DCs, in the order a tile sends its blocks */
    static const int y_dc[4][4] = {[JPEG_420] = {0, 4, 8, 13},
                                   [JPEG_422] = {0, 4},
                                   [JPEG_440] = {0, 8},
                                   [JPEG_444] = {0}};
    JpegEncoder encoder = {0};
    unsigned char work[3];
    int luma, i, j, k = 0, previous = 0;

    encoder.block_width = mode == JPEG_420 || mode == JPEG_422 ? 16 : 8;
    encoder.block_height = mode == JPEG_420 || mode == JPEG_440 ? 16 : 8;
    encoder.options.input.width = encoder.block_width + 1;
    encoder.options.input.height = encoder.block_height + 1;
    encoder.options.input.mode = mode;
    encoder.options.input.context = &encoder;
    encoder.options.input.read = read_pixels;
    encoder.options.input.write = write_bytes;
    encoder.options.work = work;
    /* the stubs send no bits. the final write is then the 3 bytes that 17
     * bits round up to */
    encoder.bit_count = 17;
    reads = writes = count = fail_at = 0;
    assert(jpeg_encode(&encoder) == -100);
    luma = encoder.block_width * encoder.block_height / 64;
    assert(reads == 4 && writes == 1 && count == 4 * (luma + 2) * 2);
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < luma + 2; ++j) {
            Symbol dc = symbols[k++], eob = symbols[k++];
            assert(dc.run == -1 && eob.run == 0 && eob.value == 0);
            if (j < luma) {
                assert(dc.codes == jpeg_luma_dc &&
                       eob.codes == jpeg_luma_ac[0]);
                assert(dc.value == y_dc[mode][j] - previous);
                previous = y_dc[mode][j];
            } else {
                assert(dc.codes == jpeg_chroma_dc &&
                       eob.codes == jpeg_chroma_ac[0]);
                assert(dc.value == 0);
            }
        }
    }

    for (fail_at = -1; fail_at <= (luma + 2) * 2; ++fail_at) {
        if (!fail_at) {
            continue;
        }
        count = reads = writes = 0;
        assert(jpeg_encode(&encoder) == (fail_at == -1 ? -99 : -fail_at));
        assert(reads == 1 && !writes && count == (fail_at == -1 ? 0 : fail_at));
    }
}

static void check_runs(void)
{
    JpegEncoder encoder = {0};
    short block[JPEG_COEFFICIENTS] = {0};
    /* block index 26 is zigzag position 18. the 17 zeros before it take a
     * 16-zero symbol and a run of 1. the 44 zeros before index 63 take two
     * 16-zero symbols and a run of 12. a nonzero last coefficient needs no
     * end-of-block */
    block[0] = -5;
    block[26] = 7;
    block[63] = -3;
    encoder.dc[JPEG_CR] = 3;
    count = fail_at = 0;
    assert(jpeg_encode_block(&encoder, block, JPEG_CR) == 0);
    assert(count == 6 && encoder.dc[JPEG_CR] == -5 && !encoder.dc[JPEG_Y] &&
           !encoder.dc[JPEG_CB]);
    assert(symbols[0].value == -8);
    assert(symbols[1].run == JPEG_MAX_RUN && symbols[1].value == 0);
    assert(symbols[2].run == 1 && symbols[2].value == 7);
    assert(symbols[3].run == JPEG_MAX_RUN && symbols[3].value == 0);
    assert(symbols[4].run == JPEG_MAX_RUN && symbols[4].value == 0);
    assert(symbols[5].run == 12 && symbols[5].value == -3);
    for (fail_at = 1; fail_at <= 6; ++fail_at) {
        count = 0;
        assert(jpeg_encode_block(&encoder, block, JPEG_CR) == -fail_at);
        assert(count == fail_at);
    }
}

int main(void)
{
    int mode;
    for (mode = JPEG_420; mode <= JPEG_444; ++mode) {
        check_scan(mode);
    }
    check_runs();
    return 0;
}
