#pragma optimization_level 0
#ifdef NONMATCHING
#include <string.h>
#endif
#include "system/jpeg_codec.h"

HuffmanCode jpeg_read_chroma_ac[JPEG_AC_SYMBOLS];
HuffmanCode jpeg_read_luma_ac[JPEG_AC_SYMBOLS];
HuffmanCode jpeg_read_chroma_dc[JPEG_DC_SYMBOLS];
HuffmanCode jpeg_read_luma_dc[JPEG_DC_SYMBOLS];
unsigned char jpeg_read_chroma_quant[JPEG_COEFFICIENTS];
unsigned char jpeg_read_luma_quant[JPEG_COEFFICIENTS];

int jpeg_read_soi(JpegDecoder *decoder)
{
    if ((jpeg_word(decoder) & 0xffff) == JPEG_SOI &&
        jpeg_byte(decoder) == JPEG_PREFIX) {
        decoder->cursor--;
        return 0;
    }
    return -1;
}

int jpeg_decoder_get_tables(JpegDecoder *decoder)
{
    if (decoder->options.input.tables) {
        if (decoder->options.input.tables[JPEG_LUMA_QUANT]) {
            jpeg_copy_bytes(decoder,
                            decoder->options.input.tables[JPEG_LUMA_QUANT],
                            jpeg_read_luma_quant, JPEG_COEFFICIENTS);
        }
        if (decoder->options.input.tables[JPEG_CHROMA_QUANT]) {
            jpeg_copy_bytes(decoder,
                            decoder->options.input.tables[JPEG_CHROMA_QUANT],
                            jpeg_read_chroma_quant, JPEG_COEFFICIENTS);
        }
        if (decoder->options.input.tables[JPEG_LUMA_DC]) {
#ifdef NONMATCHING
            memcpy(decoder->options.input.tables[JPEG_LUMA_DC],
                   jpeg_read_luma_dc, sizeof(jpeg_read_luma_dc));
#else
            jpeg_copy_words(decoder,
                            decoder->options.input.tables[JPEG_LUMA_DC],
                            (short *)jpeg_read_luma_dc, JPEG_DC_WORDS);
#endif
        }
        if (decoder->options.input.tables[JPEG_CHROMA_DC]) {
#ifdef NONMATCHING
            memcpy(decoder->options.input.tables[JPEG_CHROMA_DC],
                   jpeg_read_chroma_dc, sizeof(jpeg_read_chroma_dc));
#else
            jpeg_copy_words(decoder,
                            decoder->options.input.tables[JPEG_CHROMA_DC],
                            (short *)jpeg_read_chroma_dc, JPEG_DC_WORDS);
#endif
        }
        if (decoder->options.input.tables[JPEG_LUMA_AC]) {
#ifdef NONMATCHING
            memcpy(decoder->options.input.tables[JPEG_LUMA_AC],
                   jpeg_read_luma_ac, sizeof(jpeg_read_luma_ac));
#else
            jpeg_copy_words(decoder,
                            decoder->options.input.tables[JPEG_LUMA_AC],
                            (short *)jpeg_read_luma_ac, JPEG_AC_WORDS);
#endif
        }
        if (decoder->options.input.tables[JPEG_CHROMA_AC]) {
#ifdef NONMATCHING
            memcpy(decoder->options.input.tables[JPEG_CHROMA_AC],
                   jpeg_read_chroma_ac, sizeof(jpeg_read_chroma_ac));
#else
            jpeg_copy_words(decoder,
                            decoder->options.input.tables[JPEG_CHROMA_AC],
                            (short *)jpeg_read_chroma_ac, JPEG_AC_WORDS);
#endif
        }
    }
    return 0;
}

void jpeg_copy_words(void *codec, short *dest, const short *src,
                     unsigned short_count)
{
#ifdef NONMATCHING
    (void)codec;
    if (!short_count) {
        return;
    }
#endif
    do {
        *dest++ = *src++;
    } while (--short_count);
}

void jpeg_copy_bytes(void *codec, unsigned char *dest, const unsigned char *src,
                     unsigned byte_count)
{
#ifdef NONMATCHING
    (void)codec;
    if (!byte_count) {
        return;
    }
#endif
    do {
        *dest++ = *src++ & 0xff;
    } while (--byte_count);
}
