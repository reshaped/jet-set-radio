#include <sg_xpt.h>

/* a small VQ texture's sizes in bytes, by njGetTextureLevel's level. the level
 * is log2 of the shorter side, 0 to 6 for 1 to 64 texels. the CodeBook tables
 * give the codebook's bytes. the Index tables give the indexes', one byte to a
 * 2 by 2 square. the MM tables are for a texture with mipmaps. its indexes
 * count every level from 1 by 1 up */
Uint32 _nj_SVQCodeBookSize[7] = {0, 0, 0, 128, 128, 256, 1024};
Uint32 _nj_SVQCodeBookSizeMM[7] = {0, 0, 0, 128, 128, 512, 2048};
Uint32 _nj_SVQIndexSize[7] = {1, 1, 4, 16, 64, 256, 1024};
Uint32 _nj_SVQIndexSizeMM[7] = {1, 2, 6, 22, 86, 342, 1366};

/* a 16-bit texture's mipmaps in bytes, by the same level, 0 to 10 for 1 to 1024
 * texels. each entry sums every size from 1 by 1 up to the level's, at 2 bytes
 * a texel. the 1 by 1 size takes 4 bytes */
Uint32 _nj_ImageByteSize[11] = {
    4, 12, 44, 172, 684, 2732, 10924, 43692, 174764, 699052, 2796204,
};
