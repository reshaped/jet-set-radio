#include <assert.h>
#include "system/jpeg_codec.h"

short jpeg_planes[JPEG_CHANNELS][JPEG_TILE_SIDE][JPEG_TILE_SIDE];
short jpeg_blocks[JPEG_BLOCK_COUNT][JPEG_COEFFICIENTS];

void jpeg_downsample(JpegEncoder *encoder, int mode);
void jpeg_upsample(JpegDecoder *decoder);

/* the sample at row y and column x of a component's 2 by 2 grid of blocks */
static int sample(int component, int y, int x)
{
    int block = 4 * component + 2 * (y / 8) + x / 8;
    return jpeg_blocks[block][8 * (y % 8) + x % 8];
}

/* each chroma sample averages a cell of cell_width by cell_height plane
 * samples */
static void check_downsample(int mode)
{
    int cell_width = mode & 2 ? 1 : 2;
    int cell_height = mode & 1 ? 1 : 2;
    int count = cell_width * cell_height;
    int c, y, x, row, col;

    /* a written luma sample lies from -128 to 127, so one left at 256
     * fails */
    for (int block = 0; block < 4; ++block) {
        for (int i = 0; i < 64; ++i) {
            jpeg_blocks[block][i] = 256;
        }
    }
    jpeg_downsample(0, mode);
    for (y = 0; y < 8 * cell_height; ++y) {
        for (x = 0; x < 8 * cell_width; ++x) {
            assert(sample(0, y, x) == jpeg_planes[0][y][x] - 128);
        }
    }

    for (c = 1; c < 3; ++c) {
        for (y = 0; y < 8; ++y) {
            for (x = 0; x < 8; ++x) {
                int sum = 0;
                for (row = 0; row < cell_height; ++row) {
                    for (col = 0; col < cell_width; ++col) {
                        sum += jpeg_planes[c][y * cell_height + row]
                                          [x * cell_width + col];
                    }
                }
                /* the average rounds down, even below 0 */
                assert(sample(c, y, x) == sum / count - (sum % count < 0));
            }
        }
    }
}

/* each plane sample repeats the block sample at its scaled position. luma
 * gets its 128 back */
static void check_upsample(int luma, int cb, int cr)
{
    JpegDecoder decoder = {0};
    int modes[] = {luma, cb, cr};
    int width = luma & 2 ? 8 : 16;
    int height = luma & 1 ? 8 : 16;
    int c, y, x;

    decoder.y_sampling = luma;
    decoder.cb_sampling = cb;
    decoder.cr_sampling = cr;
    for (c = 0; c < 3; ++c) {
        for (y = 0; y < height; ++y) {
            for (x = 0; x < width; ++x) {
                jpeg_planes[c][y][x] = -1024;
            }
        }
    }
    jpeg_upsample(&decoder);
    for (c = 0; c < 3; ++c) {
        int source_width = modes[c] & 2 ? 8 : 16;
        int source_height = modes[c] & 1 ? 8 : 16;
        for (y = 0; y < height; ++y) {
            for (x = 0; x < width; ++x) {
                int value = sample(c, y * source_height / height,
                                   x * source_width / width);
                assert(jpeg_planes[c][y][x] == value + (c == 0 ? 128 : 0));
            }
        }
    }
}

int main(void)
{
    int c, y, x, luma, cb, cr;
    /* chroma sits 100 lower, so some of its cells average below 0 */
    for (c = 0; c < 3; ++c) {
        for (y = 0; y < 16; ++y) {
            for (x = 0; x < 16; ++x) {
                jpeg_planes[c][y][x] =
                    (37 * c + x * 3 + y * 5) % 256 - (c ? 100 : 0);
            }
        }
    }
    /* make the first 2 by 2 Cb cell sum to -237, an average below 0 with a
     * fraction */
    --jpeg_planes[1][0][0];
    for (luma = 0; luma < 4; ++luma) {
        check_downsample(luma);
    }

    /* give each block sample its own value, so a sample read from the wrong
     * place fails */
    for (c = 0; c < 12; ++c) {
        for (x = 0; x < 64; ++x) {
            jpeg_blocks[c][x] = 64 * c + x - 128;
        }
    }
    for (luma = 0; luma < 4; ++luma) {
        for (cb = 0; cb < 4; ++cb) {
            for (cr = 0; cr < 4; ++cr) {
                check_upsample(luma, cb, cr);
            }
        }
    }
    return 0;
}
