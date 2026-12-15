#pragma optimization_level 0
#include "system/jpeg_codec.h"

/* the sampling mode of a JPEG_GRID_* sampling byte, or -1 for any other.
 * *width and *height get the mode's tile, in pixels. pass both or neither */
int jpeg_sampling(unsigned char sampling, unsigned *width, unsigned *height)
{
    switch (sampling) {
    case JPEG_GRID_2X2:
        if (width) {
            *width = JPEG_TILE_SIDE;
            *height = JPEG_TILE_SIDE;
        }
        return JPEG_420;
    case JPEG_GRID_2X1:
        if (width) {
            *width = JPEG_TILE_SIDE;
            *height = JPEG_BLOCK_SIDE;
        }
        return JPEG_422;
    case JPEG_GRID_1X2:
        if (width) {
            *width = JPEG_BLOCK_SIDE;
            *height = JPEG_TILE_SIDE;
        }
        return JPEG_440;
    case JPEG_GRID_1X1:
        if (width) {
            *width = JPEG_BLOCK_SIDE;
            *height = JPEG_BLOCK_SIDE;
        }
        return JPEG_444;
    default:
        return -1;
    }
}

int jpeg_read_sof(JpegDecoder *decoder)
{
    struct {
        unsigned char id, sampling, quantizer, reserved;
    } component;
#ifdef NONMATCHING
    unsigned cb_w, cb_h, cr_w, cr_h;
    if ((jpeg_word(decoder) & 0xffff) != JPEG_SOF_SIZE) {
        return -1;
    }
#else
    jpeg_word(decoder);
#endif
    if (jpeg_byte(decoder) != JPEG_PRECISION) {
        return JPEG_UNSUPPORTED;
    }
    decoder->height = jpeg_word(decoder) & 0xffff;
    decoder->width = jpeg_word(decoder) & 0xffff;
    if (jpeg_byte(decoder) != JPEG_CHANNELS) {
        return JPEG_UNSUPPORTED;
    }

    component.id = jpeg_byte(decoder);
    component.sampling = jpeg_byte(decoder);
    component.quantizer = jpeg_byte(decoder);
    if (component.id != JPEG_ID_Y || component.quantizer != JPEG_QUANT_Y) {
        return -1;
    }
    decoder->y_sampling = jpeg_sampling(
        component.sampling, &decoder->block_width, &decoder->block_height);
    if (decoder->y_sampling == (unsigned)-1) {
        return JPEG_UNSUPPORTED;
    }

    component.id = jpeg_byte(decoder);
    component.sampling = jpeg_byte(decoder);
    component.quantizer = jpeg_byte(decoder);
    if (component.id != JPEG_ID_CB ||
        component.quantizer != JPEG_QUANT_CHROMA) {
        return JPEG_UNSUPPORTED;
    }
#ifdef NONMATCHING
    /* the port also refuses chroma sampled more finely than luma, whose
     * sampling alone sizes the decoder's tile */
    decoder->cb_sampling = jpeg_sampling(component.sampling, &cb_w, &cb_h);
    if (decoder->cb_sampling == (unsigned)-1 || cb_w > decoder->block_width ||
        cb_h > decoder->block_height) {
        return JPEG_UNSUPPORTED;
    }
#else
    decoder->cb_sampling = jpeg_sampling(component.sampling, 0, 0);
    if (decoder->cb_sampling == (unsigned)-1) {
        return JPEG_UNSUPPORTED;
    }
#endif

    component.id = jpeg_byte(decoder);
    component.sampling = jpeg_byte(decoder);
    component.quantizer = jpeg_byte(decoder);
    if (component.id != JPEG_ID_CR ||
        component.quantizer != JPEG_QUANT_CHROMA) {
        return JPEG_UNSUPPORTED;
    }
#ifdef NONMATCHING
    decoder->cr_sampling = jpeg_sampling(component.sampling, &cr_w, &cr_h);
    if (decoder->cr_sampling == (unsigned)-1 || cr_w > decoder->block_width ||
        cr_h > decoder->block_height) {
        return JPEG_UNSUPPORTED;
    }
#else
    decoder->cr_sampling = jpeg_sampling(component.sampling, 0, 0);
    if (decoder->cr_sampling == (unsigned)-1) {
        return JPEG_UNSUPPORTED;
    }
#endif
    return 0;
}

int jpeg_read_sos(JpegDecoder *decoder)
{
#ifdef NONMATCHING
    if ((jpeg_word(decoder) & 0xffff) != JPEG_SOS_SIZE) {
        return -1;
    }
#else
    /* the original stores the length past the length word and never reads it.
     * (void)sizeof marks length as used, and evaluates nothing */
    unsigned length = (jpeg_word(decoder) & 0xffff) - JPEG_LENGTH_BYTES;
    (void)sizeof(length);
#endif
    if (jpeg_byte(decoder) != JPEG_CHANNELS) {
        return JPEG_UNSUPPORTED;
    }
    if (jpeg_byte(decoder) != JPEG_ID_Y || jpeg_byte(decoder) != JPEG_SCAN_Y) {
        return JPEG_UNSUPPORTED;
    }
    if (jpeg_byte(decoder) != JPEG_ID_CB ||
        jpeg_byte(decoder) != JPEG_SCAN_CHROMA) {
        return JPEG_UNSUPPORTED;
    }
    if (jpeg_byte(decoder) != JPEG_ID_CR ||
        jpeg_byte(decoder) != JPEG_SCAN_CHROMA) {
        return JPEG_UNSUPPORTED;
    }
    if (jpeg_byte(decoder) != JPEG_SPECTRAL_START) {
        return JPEG_UNSUPPORTED;
    }
    if (jpeg_byte(decoder) != JPEG_COEFFICIENTS - 1) {
        return JPEG_UNSUPPORTED;
    }
    if (jpeg_byte(decoder) != JPEG_APPROXIMATION) {
        return JPEG_UNSUPPORTED;
    }
    return 0;
}
