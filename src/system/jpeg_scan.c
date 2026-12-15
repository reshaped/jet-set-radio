#pragma optimization_level 0
#include "system/jpeg_codec.h"

int jpeg_begin_scan(JpegDecoder *decoder)
{
    decoder->interval_count = 0;
    decoder->dc[JPEG_Y] = decoder->dc[JPEG_CB] = decoder->dc[JPEG_CR] = 0;
    decoder->bit_position = JPEG_REWIND_BITS;
    decoder->bytes_read = 0;
    return jpeg_refill(decoder);
}

int jpeg_end_scan(JpegDecoder *decoder)
{
    return 0;
}
