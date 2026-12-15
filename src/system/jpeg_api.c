#pragma optimization_level 0
#include "system/jpeg_codec.h"

unsigned jpeg_work_size;
void *jpeg_work;

int jpeg_set_work(void *work, unsigned size)
{
#ifdef NONMATCHING
    if (work && size >= JPEG_MIN_WORK && size <= JPEG_MAX_WORK) {
#else
    if (work && size >= JPEG_MIN_WORK) {
#endif
        jpeg_work = work;
        jpeg_work_size = size;
        return 0;
    }
    jpeg_work = 0;
    jpeg_work_size = 0;
    return -1;
}

int jpeg_write_image(JpegWrite *input)
{
    EncodeOptions options;
    int status;
    if (jpeg_work) {
#ifdef NONMATCHING
        if (!input) {
            return JPEG_INVALID_ARGUMENT;
        }
#endif
        options.input.width = input->width;
        options.input.height = input->height;
        options.input.mode = input->mode;
        options.input.read = input->read;
        options.input.write = input->write;
        options.input.context = input->context;
        options.input.tables = input->tables;
        options.work = jpeg_work;
        options.size = jpeg_work_size;
        status = jpeg_encoder_init(&jpeg_encoder, &options);
        if (status >= 0 &&
            (status = jpeg_encoder_write_header(&jpeg_encoder)) >= 0 &&
            (status = jpeg_encode(&jpeg_encoder)) >= 0) {
            return jpeg_encoder_write_end(&jpeg_encoder);
        }
        return status;
    }
    return JPEG_NO_WORKSPACE;
}

int jpeg_read_image(JpegRead *input)
{
    DecodeOptions options;
    int status;
    if (jpeg_work) {
#ifdef NONMATCHING
        if (!input) {
            return JPEG_INVALID_ARGUMENT;
        }
#endif
        options.input.jpeg = input->jpeg;
        options.input.write = input->write;
        options.input.info = input->info;
        options.input.context = input->context;
        options.input.tables = input->tables;
        options.work = jpeg_work;
        options.size = jpeg_work_size;
        status = jpeg_decoder_init(&jpeg_decoder, &options);
        if (status >= 0 && (status = jpeg_read_soi(&jpeg_decoder)) >= 0 &&
            (status = jpeg_decode(&jpeg_decoder)) >= 0) {
            return jpeg_decoder_get_tables(&jpeg_decoder);
        }
        return status;
    }
    return JPEG_NO_WORKSPACE;
}

int jpeg_copy_info(JpegInfo *info, void *context)
{
    JpegInfo *out = context;
    out->width = info->width;
    out->height = info->height;
    out->y_sampling = info->y_sampling;
    return 0;
}

int jpeg_get_info(JpegInfo *info, void *jpeg)
{
    DecodeOptions options;
    int status;
    if (jpeg_work) {
        if (info && jpeg) {
            options.input.jpeg = jpeg;
            options.input.write = 0;
            options.input.info = jpeg_copy_info;
            options.input.context = info;
            options.input.tables = 0;
            options.work = jpeg_work;
            options.size = jpeg_work_size;
            status = jpeg_decoder_init(&jpeg_decoder, &options);
            if (status >= 0 && (status = jpeg_read_soi(&jpeg_decoder)) >= 0 &&
                (status = jpeg_decode(&jpeg_decoder)) >= 0) {
                return jpeg_decoder_get_tables(&jpeg_decoder);
            }
            return status;
        }
        return JPEG_INVALID_ARGUMENT;
    }
    return JPEG_NO_WORKSPACE;
}
