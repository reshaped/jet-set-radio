#pragma optimization_level 0
#include "system/jpeg_codec.h"

#define BLOCKS ((short (*)[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE])jpeg_blocks)

/* each chroma channel fills only the first of its blocks, with a sample for
 * each sampling cell. a sample is its cell's mean, rounded down. LUMA alone
 * subtracts JPEG_LEVEL_SHIFT, as jpeg_rgb_to_ycbcr already centers chroma on
 * 0 */
#define LUMA(block, y, x, row, col)                                            \
    {                                                                          \
        volatile int by = (y), bx = (x), py = (row), px = (col);               \
        BLOCKS[block][by][bx] =                                                \
            jpeg_planes[JPEG_Y][py][px] - JPEG_LEVEL_SHIFT;                    \
    }
#define START(c, row, col)                                                     \
    {                                                                          \
        volatile int py = (row), px = (col);                                   \
        sum = jpeg_planes[c][py][px];                                          \
    }
#define ADD(c, row, col)                                                       \
    {                                                                          \
        volatile int py = (row), px = (col);                                   \
        sum += jpeg_planes[c][py][px];                                         \
    }
#define STORE(c, y, x, shift)                                                  \
    {                                                                          \
        volatile int by = (y), bx = (x);                                       \
        BLOCKS[(c) * JPEG_BLOCKS_PER_CHANNEL][by][bx] = sum >> (shift);        \
    }

#define CHROMA_420(c)                                                          \
    START(c, row420, col420)                                                   \
    ADD(c, row420, col420 + 1)                                                 \
    ADD(c, row420 + 1, col420)                                                 \
    ADD(c, row420 + 1, col420 + 1)                                             \
    STORE(c, y420, x420, 2)

#define CHROMA_422(c)                                                          \
    START(c, y422, col422)                                                     \
    ADD(c, y422, col422 + 1)                                                   \
    STORE(c, y422, x422, 1)

#define CHROMA_440(c)                                                          \
    START(c, row440, x440)                                                     \
    ADD(c, row440 + 1, x440)                                                   \
    STORE(c, y440, x440, 1)

#define CHROMA_444(c)                                                          \
    {                                                                          \
        volatile int by = y444, bx = x444, py = y444, px = x444;               \
        BLOCKS[(c) * JPEG_BLOCKS_PER_CHANNEL][by][bx] =                        \
            jpeg_planes[c][py][px];                                            \
    }

void jpeg_downsample(JpegEncoder *encoder, int mode)
{
    unsigned sum;
    int y420, row420, x420, col420;
    int y422, x422, col422;
    int y440, row440, x440;
    int y444, x444;

    if (mode == JPEG_420) {
        for (y420 = 0, row420 = 0; y420 < JPEG_BLOCK_SIDE;
             ++y420, row420 += 2) {
            for (x420 = 0, col420 = 0; x420 < JPEG_BLOCK_SIDE;
                 ++x420, col420 += 2) {
                LUMA(0, y420, x420, y420, x420)
                LUMA(1, y420, x420, y420, x420 + JPEG_BLOCK_SIDE)
                LUMA(2, y420, x420, y420 + JPEG_BLOCK_SIDE, x420)
                LUMA(3, y420, x420, y420 + JPEG_BLOCK_SIDE,
                     x420 + JPEG_BLOCK_SIDE)
                CHROMA_420(JPEG_CB)
                CHROMA_420(JPEG_CR)
            }
        }
    } else if (mode == JPEG_422) {
        for (y422 = 0; y422 < JPEG_BLOCK_SIDE; ++y422) {
            for (x422 = 0, col422 = 0; x422 < JPEG_BLOCK_SIDE;
                 ++x422, col422 += 2) {
                LUMA(0, y422, x422, y422, x422)
                LUMA(1, y422, x422, y422, x422 + JPEG_BLOCK_SIDE)
                CHROMA_422(JPEG_CB)
                CHROMA_422(JPEG_CR)
            }
        }
    } else if (mode == JPEG_440) {
        for (y440 = 0, row440 = 0; y440 < JPEG_BLOCK_SIDE;
             ++y440, row440 += 2) {
            for (x440 = 0; x440 < JPEG_BLOCK_SIDE; ++x440) {
                LUMA(0, y440, x440, y440, x440)
                LUMA(2, y440, x440, y440 + JPEG_BLOCK_SIDE, x440)
                CHROMA_440(JPEG_CB)
                CHROMA_440(JPEG_CR)
            }
        }
    } else if (mode == JPEG_444) {
        for (y444 = 0; y444 < JPEG_BLOCK_SIDE; ++y444) {
            for (x444 = 0; x444 < JPEG_BLOCK_SIDE; ++x444) {
                LUMA(0, y444, x444, y444, x444)
                CHROMA_444(JPEG_CB)
                CHROMA_444(JPEG_CR)
            }
        }
    }
}
