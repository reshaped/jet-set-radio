#pragma optimization_level 0
#include "system/jpeg_codec.h"

/* write the inverse transform of input's column to output's row of the same
 * number. jpeg_inverse_block makes two passes of it, whose transposes cancel */
#define INVERSE_COLUMN(input, output, column)                                  \
    {                                                                          \
        int sum, row;                                                          \
        for (row = 0; row < JPEG_BLOCK_SIDE; ++row) {                          \
            int k;                                                             \
            sum = 0;                                                           \
            for (k = 0; k < JPEG_BLOCK_SIDE; ++k) {                            \
                volatile int src_row = k, src_col = column;                    \
                volatile int dct_row = k, dct_col = row;                       \
                sum += input[src_row][src_col] * jpeg_dct[dct_row][dct_col];   \
            }                                                                  \
            {                                                                  \
                volatile int dst_row = column, dst_col = row;                  \
                output[dst_row][dst_col] =                                     \
                    (sum + JPEG_DCT_ROUND) >> JPEG_DCT_SHIFT;                  \
            }                                                                  \
        }                                                                      \
    }

void jpeg_inverse_block(short block[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE])
{
    int tmp[JPEG_BLOCK_SIDE][JPEG_BLOCK_SIDE];
    int x, y;
    for (x = 0; x < JPEG_BLOCK_SIDE; ++x) {
        INVERSE_COLUMN(block, tmp, x)
    }
    for (y = 0; y < JPEG_BLOCK_SIDE; ++y) {
        INVERSE_COLUMN(tmp, block, y)
    }
}
