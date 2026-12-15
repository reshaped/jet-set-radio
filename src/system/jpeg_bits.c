#pragma optimization_level 0
#include "system/jpeg_codec.h"

/* the restart and EOI markers' codes, the byte after JPEG_PREFIX. JpegMarker's
 * values hold both bytes */
#define RST0 0xd0
#define RST7 0xd7
#define EOI 0xd9

int jpeg_read_bits(JpegDecoder *decoder, short *value, short count)
{
    int i;
#ifdef NONMATCHING
    if (count < 0 || count > JPEG_CODE_BITS ||
        decoder->options.size <= JPEG_REWIND_BYTES) {
        return -1;
    }
#endif
    *value = 0;
    for (i = 0; i < count; ++i) {
        unsigned index = decoder->bit_position >> 3;
        unsigned bit = decoder->bit_position & 7;
        unsigned char *buffer = decoder->options.work;
        unsigned mask = buffer[index] & (unsigned char)(1 << (7 - bit));
        if (mask) {
#ifdef NONMATCHING
            *value |= (short)(1U << (count - 1 - i));
#else
            *value |= 1 << (count - 1 - i);
#endif
        }
        decoder->bit_position++;
        if (decoder->bit_position >= decoder->options.size * 8) {
            if (jpeg_refill(decoder) < 0) {
                return -1;
            }
        }
    }
    return 0;
}

int jpeg_refill(JpegDecoder *decoder)
{
    unsigned char *buffer;
    unsigned char marker, byte;
    unsigned char *cursor, *prefix;
    unsigned size, i;
#ifdef NONMATCHING
    if (decoder->options.size <= JPEG_REWIND_BYTES) {
        return -1;
    }
#endif
    /* carry the workspace's last JPEG_REWIND_BYTES to its start, and fill the
     * rest from the stream */
    decoder->bit_position = JPEG_REWIND_BITS;
    decoder->bytes_read = 0;
    buffer = decoder->options.work;
    prefix = buffer;
    cursor = buffer + decoder->options.size - JPEG_REWIND_BYTES;
    for (i = 0; i < JPEG_REWIND_BYTES; ++i) {
        *prefix++ = *cursor++ & 0xff;
    }
    size = JPEG_REWIND_BYTES;
    cursor = buffer + JPEG_REWIND_BYTES;
    do {
        byte = jpeg_byte(decoder);
        if (byte == JPEG_PREFIX) {
            marker = jpeg_byte(decoder);
#ifdef NONMATCHING
            while (marker == JPEG_PREFIX) {
                marker = jpeg_byte(decoder);
            }
#endif
            if (marker == EOI) {
#ifdef NONMATCHING
                /* the port backs the cursor up to EOI and zeroes the rest of
                 * the buffer. the original leaves what the buffer held */
                decoder->cursor -= 2;
                while (size < decoder->options.size) {
                    *cursor++ = 0;
                    ++size;
                }
#endif
                break;
            }
            if (marker >= RST0 && marker <= RST7) {
                decoder->bytes_read += 2;
            } else if (marker == 0) {
                *cursor++ = byte;
                ++size;
                decoder->bytes_read += 2;
            }
        } else {
            *cursor++ = byte;
            ++size;
            ++decoder->bytes_read;
        }
    } while (size < decoder->options.size);
    return 0;
}
