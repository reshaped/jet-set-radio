#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_components.h"

void jpeg_dequantize_block(short *block, unsigned char *quant);

#define LUMA(index)                                                            \
    jpeg_dequantize_block(jpeg_blocks[index], jpeg_read_luma_quant)
#define CHROMA(index)                                                          \
    jpeg_dequantize_block(jpeg_blocks[index], jpeg_read_chroma_quant)

void jpeg_dequantize(JpegDecoder *decoder)
{
    JPEG_COMPONENT(decoder->y_sampling, JPEG_Y_BASE, LUMA)
    JPEG_COMPONENT(decoder->cb_sampling, JPEG_CB_BASE, CHROMA)
    JPEG_COMPONENT(decoder->cr_sampling, JPEG_CR_BASE, CHROMA)
}

void jpeg_dequantize_block(short *block, unsigned char *quant)
{
    unsigned count = JPEG_COEFFICIENTS;
    do {
        *block++ *= *quant & 0xff;
        ++quant;
    } while (--count);
}
