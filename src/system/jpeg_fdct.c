#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_components.h"

void jpeg_fdct_block(short block[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE]);

#define FDCT(i) jpeg_fdct_block((short (*)[JPEG_BLOCK_SIDE])jpeg_blocks[i])

void jpeg_fdct(JpegEncoder *encoder, int mode)
{
    JPEG_COMPONENT(mode, JPEG_Y_BASE, FDCT)
    FDCT(JPEG_CB_BASE);
    FDCT(JPEG_CR_BASE);
}

void jpeg_fdct_block(short block[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE])
{
    int tmp[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE];
    int y, x;

    for (y = 0; y < JPEG_BLOCK_SIDE; ++y) {
        int u;
        for (u = 0; u < JPEG_BLOCK_SIDE; ++u) {
            int sum = 0;
            int k;
            for (k = 0; k < JPEG_BLOCK_SIDE; ++k) {
                volatile int row = y, col = k;
                volatile int basis = u, sample = k;
                sum += block[row][col] * jpeg_dct[basis][sample];
            }
            {
                volatile int row = y, col = u;
                tmp[row][col] = (sum + JPEG_DCT_ROUND) >> JPEG_DCT_SHIFT;
            }
        }
    }
    for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
        int v;
        for (v = 0; v < JPEG_BLOCK_SIDE; ++v) {
            int sum = 0;
            int k;
            for (k = 0; k < JPEG_BLOCK_SIDE; ++k) {
                volatile int row = k, col = x;
                volatile int basis = v, sample = k;
                sum += tmp[row][col] * jpeg_dct[basis][sample];
            }
            {
                volatile int row = v, col = x;
                block[row][col] = (sum + JPEG_DCT_ROUND) >> JPEG_DCT_SHIFT;
            }
        }
    }
}
