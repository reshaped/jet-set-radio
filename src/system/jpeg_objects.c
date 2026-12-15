#pragma optimization_level 0
#include "system/jpeg_codec.h"
#include "system/cpp_runtime.h"

JpegDecoder jpeg_decoder;
GlobalObject jpeg_decoder_record;
JpegEncoder jpeg_encoder;
GlobalObject jpeg_encoder_record;

JpegDecoder *make_decoder(JpegDecoder *decoder);
JpegEncoder *make_encoder(JpegEncoder *encoder);
JpegDecoder *destroy_decoder(JpegDecoder *decoder, short release);
JpegEncoder *destroy_encoder(JpegEncoder *encoder, short release);

void init_jpeg_objects(void)
{
    __register_global_object(make_encoder(&jpeg_encoder),
                             (Destructor)destroy_encoder, &jpeg_encoder_record);
    __register_global_object(make_decoder(&jpeg_decoder),
                             (Destructor)destroy_decoder, &jpeg_decoder_record);
}

JpegDecoder *destroy_decoder(JpegDecoder *decoder, short release)
{
    if (decoder) {
        decoder->vtable = &jpeg_decoder_vtable;
        if (release > 0) {
            __dl__FPv(decoder);
#ifdef NONMATCHING
            /* the port returns null for the codec it frees, where the original
             * returns the freed pointer */
            return 0;
#endif
        }
    }
    return decoder;
}

JpegDecoder *make_decoder(JpegDecoder *decoder)
{
    decoder->vtable = &jpeg_decoder_vtable;
    decoder->width = 0;
    decoder->height = 0;
    decoder->y_sampling = JPEG_420;
    decoder->cb_sampling = JPEG_444;
    decoder->cr_sampling = JPEG_444;
    decoder->block_width = decoder->block_height = JPEG_TILE_SIDE;
    decoder->bit_position = JPEG_REWIND_BITS;
    decoder->bytes_read = 0;
    decoder->dc[JPEG_Y] = decoder->dc[JPEG_CB] = decoder->dc[JPEG_CR] = 0;
    decoder->cursor = 0;
    decoder->restart_interval = 0;
    decoder->interval_count = 0;
    decoder->info_only = 0;
    return decoder;
}

JpegEncoder *destroy_encoder(JpegEncoder *encoder, short release)
{
    if (encoder) {
        encoder->vtable = &jpeg_encoder_vtable;
        if (release > 0) {
            __dl__FPv(encoder);
#ifdef NONMATCHING
            /* the port returns null for the codec it frees, where the original
             * returns the freed pointer */
            return 0;
#endif
        }
    }
    return encoder;
}

JpegEncoder *make_encoder(JpegEncoder *encoder)
{
    encoder->vtable = &jpeg_encoder_vtable;
    encoder->block_width = encoder->block_height = JPEG_TILE_SIDE;
    encoder->bit_count = 0;
    encoder->dc[JPEG_Y] = encoder->dc[JPEG_CB] = encoder->dc[JPEG_CR] = 0;
    return encoder;
}
