#pragma optimization_level 0
#include "system/jpeg_codec.h"

#define BLOCKS ((short (*)[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE])jpeg_blocks)

/* LUMA adds back JPEG_LEVEL_SHIFT. chroma stays centered on 0, as jpeg_to_rgb
 * takes it */
#define LUMA(block, row, col)                                                  \
    {                                                                          \
        volatile int py = y, px = x, by = (row), bx = (col);                   \
        jpeg_planes[JPEG_Y][py][px] =                                          \
            BLOCKS[block][by][bx] + JPEG_LEVEL_SHIFT;                          \
    }
#define CHROMA(c, block, row, col)                                             \
    {                                                                          \
        volatile int py = y, px = x, by = (row), bx = (col);                   \
        jpeg_planes[c][py][px] =                                               \
            BLOCKS[(c) * JPEG_BLOCKS_PER_CHANNEL + (block)][by][bx];           \
    }

#define SAME(i) (i)
#define HALF(i) ((i) >> 1)
#define DOUBLE(i) ((i) << 1)

/* EXPAND fills plane c across the w by h tile from the channel's blocks,
 * which sampling lays out. x2 and y2 serve an axis that has two blocks. each
 * maps a coordinate within half the tile to one within that half's block. x1
 * and y1 serve an axis with one block, and map a coordinate within the tile.
 * SAME keeps a coordinate, HALF repeats each sample, and DOUBLE skips every
 * other */
#define EXPAND(c, sampling, w, h, x2, y2, x1, y1)                              \
    switch (sampling) {                                                        \
    case JPEG_420:                                                             \
        for (y = 0; y < (h) / 2; ++y) {                                        \
            for (x = 0; x < (w) / 2; ++x)                                      \
                CHROMA(c, 0, y2(y), x2(x))                                     \
            for (x = (w) / 2; x < (w); ++x)                                    \
                CHROMA(c, 1, y2(y), x2(x - (w) / 2))                           \
        }                                                                      \
        for (y = (h) / 2; y < (h); ++y) {                                      \
            for (x = 0; x < (w) / 2; ++x)                                      \
                CHROMA(c, 2, y2(y - (h) / 2), x2(x))                           \
            for (x = (w) / 2; x < (w); ++x)                                    \
                CHROMA(c, 3, y2(y - (h) / 2), x2(x - (w) / 2))                 \
        }                                                                      \
        break;                                                                 \
    case JPEG_422:                                                             \
        for (y = 0; y < (h); ++y) {                                            \
            for (x = 0; x < (w) / 2; ++x)                                      \
                CHROMA(c, 0, y1(y), x2(x))                                     \
            for (x = (w) / 2; x < (w); ++x)                                    \
                CHROMA(c, 1, y1(y), x2(x - (w) / 2))                           \
        }                                                                      \
        break;                                                                 \
    case JPEG_440:                                                             \
        for (y = 0; y < (h) / 2; ++y) {                                        \
            for (x = 0; x < (w); ++x)                                          \
                CHROMA(c, 0, y2(y), x1(x))                                     \
        }                                                                      \
        for (y = (h) / 2; y < (h); ++y) {                                      \
            for (x = 0; x < (w); ++x)                                          \
                CHROMA(c, 2, y2(y - (h) / 2), x1(x))                           \
        }                                                                      \
        break;                                                                 \
    case JPEG_444:                                                             \
        for (y = 0; y < (h); ++y) {                                            \
            for (x = 0; x < (w); ++x)                                          \
                CHROMA(c, 0, y1(y), x1(x))                                     \
        }                                                                      \
        break;                                                                 \
    }

void jpeg_upsample(JpegDecoder *decoder)
{
    int y, x;
    if (decoder->y_sampling == JPEG_420) {
        for (y = 0; y < JPEG_BLOCK_SIDE; ++y) {
            for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
                LUMA(0, y, x)
            }
            for (x = JPEG_BLOCK_SIDE; x < JPEG_TILE_SIDE; ++x) {
                LUMA(1, y, x - JPEG_BLOCK_SIDE)
            }
        }
        for (y = JPEG_BLOCK_SIDE; y < JPEG_TILE_SIDE; ++y) {
            for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
                LUMA(2, y - JPEG_BLOCK_SIDE, x)
            }
            for (x = JPEG_BLOCK_SIDE; x < JPEG_TILE_SIDE; ++x) {
                LUMA(3, y - JPEG_BLOCK_SIDE, x - JPEG_BLOCK_SIDE)
            }
        }
        EXPAND(JPEG_CB, decoder->cb_sampling, JPEG_TILE_SIDE, JPEG_TILE_SIDE,
               SAME, SAME, HALF, HALF)
        EXPAND(JPEG_CR, decoder->cr_sampling, JPEG_TILE_SIDE, JPEG_TILE_SIDE,
               SAME, SAME, HALF, HALF)
    } else if (decoder->y_sampling == JPEG_422) {
        for (y = 0; y < JPEG_BLOCK_SIDE; ++y) {
            for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
                LUMA(0, y, x)
            }
            for (x = JPEG_BLOCK_SIDE; x < JPEG_TILE_SIDE; ++x) {
                LUMA(1, y, x - JPEG_BLOCK_SIDE)
            }
        }
        EXPAND(JPEG_CB, decoder->cb_sampling, JPEG_TILE_SIDE, JPEG_BLOCK_SIDE,
               SAME, DOUBLE, HALF, SAME)
        EXPAND(JPEG_CR, decoder->cr_sampling, JPEG_TILE_SIDE, JPEG_BLOCK_SIDE,
               SAME, DOUBLE, HALF, SAME)
    } else if (decoder->y_sampling == JPEG_440) {
        for (y = 0; y < JPEG_BLOCK_SIDE; ++y) {
            for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
                LUMA(0, y, x)
            }
        }
        for (y = JPEG_BLOCK_SIDE; y < JPEG_TILE_SIDE; ++y) {
            for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
                LUMA(2, y - JPEG_BLOCK_SIDE, x)
            }
        }
        EXPAND(JPEG_CB, decoder->cb_sampling, JPEG_BLOCK_SIDE, JPEG_TILE_SIDE,
               DOUBLE, SAME, SAME, HALF)
        EXPAND(JPEG_CR, decoder->cr_sampling, JPEG_BLOCK_SIDE, JPEG_TILE_SIDE,
               DOUBLE, SAME, SAME, HALF)
    } else if (decoder->y_sampling == JPEG_444) {
        for (y = 0; y < JPEG_BLOCK_SIDE; ++y) {
            for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
                LUMA(0, y, x)
            }
        }
        EXPAND(JPEG_CB, decoder->cb_sampling, JPEG_BLOCK_SIDE, JPEG_BLOCK_SIDE,
               DOUBLE, DOUBLE, SAME, SAME)
        EXPAND(JPEG_CR, decoder->cr_sampling, JPEG_BLOCK_SIDE, JPEG_BLOCK_SIDE,
               DOUBLE, DOUBLE, SAME, SAME)
    }
}
