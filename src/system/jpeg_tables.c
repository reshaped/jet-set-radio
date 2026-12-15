#include "system/jpeg_codec.h"

const JpegDecoderTable jpeg_decoder_vtable = {
    0,           0, jpeg_decoder_init, jpeg_read_soi, jpeg_decoder_get_tables,
    jpeg_decode,
};

const JpegEncoderTable jpeg_encoder_vtable = {
    0,
    0,
    jpeg_encoder_init,
    jpeg_encoder_write_header,
    jpeg_encoder_write_end,
    jpeg_encode,
};

/* nothing reads global_constructors, so init_jpeg_objects never runs */
void (*const global_constructors[])(void) = {init_jpeg_objects, 0};
