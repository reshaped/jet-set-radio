#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_components.h"

void jpeg_quantize_block(short *block, unsigned char *table);

#define QUANTIZE_Y(i) jpeg_quantize_block(jpeg_blocks[i], jpeg_luma_quant[0])

void jpeg_quantize(JpegEncoder *encoder, int mode)
{
    JPEG_COMPONENT(mode, JPEG_Y_BASE, QUANTIZE_Y)
    jpeg_quantize_block(jpeg_blocks[JPEG_CB_BASE], jpeg_chroma_quant[0]);
    jpeg_quantize_block(jpeg_blocks[JPEG_CR_BASE], jpeg_chroma_quant[0]);
}

/* each quotient truncates toward 0, where T.81 rounds to the nearest */
void jpeg_quantize_block(short *block, unsigned char *table)
{
    int remaining = JPEG_COEFFICIENTS;
    do {
        int value = *block;
        *block++ = value / (*table++ & 0xff);
    } while (--remaining);
}
