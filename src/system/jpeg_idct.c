#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/jpeg_components.h"

#define INVERT(index)                                                          \
    jpeg_inverse_block((short (*)[JPEG_BLOCK_SIDE])jpeg_blocks[index])

void jpeg_inverse_dct(JpegDecoder *decoder)
{
    JPEG_COMPONENT(decoder->y_sampling, JPEG_Y_BASE, INVERT)
    JPEG_COMPONENT(decoder->cb_sampling, JPEG_CB_BASE, INVERT)
    JPEG_COMPONENT(decoder->cr_sampling, JPEG_CR_BASE, INVERT)
}
