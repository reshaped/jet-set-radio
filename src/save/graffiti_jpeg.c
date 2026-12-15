/* a tag's JPEG holds color only. a saved tag keeps its transparency in a bit
 * mask beside the JPEG, which refresh_graffiti_entry applies after decoding */
#include "save/graffiti_jpeg.h"
#include "graffiti/graffiti_menu.h"
#include "save/backup.h"
#include "task/pool.h"
#include "system/jpeg.h"
#include "archives/buffers.h"

/* one encode_graffiti_jpeg call. pixels is the tag it reads, and output where
 * its next chunk of JPEG goes. size counts the bytes offered so far, which can
 * pass capacity */
typedef struct {
    unsigned char *output;
    int capacity, size;
    unsigned short *pixels;
} GraffitiEncoding;

/* a tag is TAG_HEIGHT pixels high, at every size. each pixel is PIXEL_BYTES
 * of ARGB1555 */
enum { TAG_HEIGHT = 128, PIXEL_BYTES = 2 };
/* ARGB1555's alpha bit */
enum { GRAFFITI_OPAQUE = 0x8000 };
/* the indexes of a decoded pixel's bytes */
enum { CHANNEL_BLUE, CHANNEL_GREEN, CHANNEL_RED };
/* the states of graffiti_format.key.alpha. KEY_UNSET makes the first pixel
 * decoded the key, and KEY_NONE decodes every pixel opaque */
enum { KEY_UNSET = 0, KEY_NONE = 128, KEY_SET = 255 };

/* the tag being decoded: its size in pixels and its color key. key's fields
 * are in the order of a decoded pixel's bytes, since write_graffiti_block
 * copies a pixel onto it */
typedef struct {
    unsigned short width, height;
    struct {
        unsigned char blue, green, red, alpha;
    } key;
} GraffitiFormat;

GraffitiFormat graffiti_format;
unsigned graffiti_tolerance;

int read_graffiti_block(JpegBlock *block, void *context);
int append_jpeg_data(void *data, int size, void *context);
int write_graffiti_block(JpegBlock *block, void *context);

int encode_graffiti_jpeg(unsigned char *output, unsigned short *pixels,
                         unsigned width, unsigned height, int capacity)
{
    GraffitiEncoding encoding;
    JpegWrite options;
    unsigned char luma[64] = {
        16, 8,  8,  16, 24, 32, 40, 48, 8,  8,  16, 24, 32, 40, 48, 56,
        8,  16, 24, 32, 40, 48, 56, 64, 16, 24, 32, 40, 48, 56, 64, 72,
        24, 32, 40, 48, 56, 64, 72, 80, 32, 40, 48, 56, 64, 72, 80, 80,
        40, 48, 56, 64, 72, 80, 80, 80, 48, 56, 64, 72, 80, 80, 80, 80};
    unsigned char chroma[64] = {
        10, 10, 10, 25, 45, 50, 50, 50, 10, 10, 15, 35, 50, 50, 50, 50,
        10, 15, 35, 50, 50, 50, 50, 50, 25, 35, 50, 50, 50, 50, 50, 50,
        45, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
        50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50};
    void *tables[JPEG_TABLE_COUNT];

    encoding.output = output;
    encoding.capacity = capacity;
    encoding.size = 0;
    encoding.pixels = pixels;
    clear_bytes(tables, sizeof(tables));
    options.width = width;
    options.height = height;
    options.mode = JPEG_420;
    options.read = read_graffiti_block;
    options.write = append_jpeg_data;
    tables[JPEG_LUMA_QUANT] = luma;
    tables[JPEG_CHROMA_QUANT] = chroma;
    options.context = &encoding;
    options.tables = tables;
    if (jpeg_write_image(&options) < 0) {
        return -1;
    }
    return encoding.size;
}

#pragma push
#pragma opt_unroll_loops off
#pragma opt_loop_invariants off

/* JpegWrite's read callback. it copies the block at (x, y), clipped to the
 * image. each 4-bit channel is widened to 8 bits by repeating it */
int read_graffiti_block(JpegBlock *block, void *context)
{
    GraffitiEncoding *encoding = context;
    unsigned short *src =
        encoding->pixels + (block->y * block->width + block->x);
    unsigned width = block->width - block->x;
    unsigned height = block->height - block->y;
    unsigned *dst;
    unsigned x, y;

    if (width >= block->block_width) {
        width = block->block_width;
    }
    if (height >= block->block_height) {
        height = block->block_height;
    }
    dst = block->pixels;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            unsigned short pixel = src[x];
            unsigned red = (pixel & 0xf00) >> 4;
            unsigned green = pixel & 0xf0;
            unsigned blue = (pixel & 0xf) << 4;
            red |= red >> 4;
            green |= green >> 4;
            blue |= blue >> 4;
            dst[x] = (red << 16) | (green << 8) | blue;
        }
        src += block->width;
        dst += block->block_width;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma opt_propagation off

/* JpegWrite's write callback, which refuses with -1 a chunk that would pass
 * capacity */
int append_jpeg_data(void *data, int size, void *context)
{
    GraffitiEncoding *encoding = context;
    encoding->size += size;
    if (encoding->size <= encoding->capacity) {
        njMemCopy(encoding->output, data, size);
        encoding->output += size;
    } else {
        return -1;
    }
    return 0;
}
#pragma pop

int decode_graffiti_jpeg(void *jpeg, int size_index, int transparent)
{
    JpegRead options;
    /* each graffiti size's tag width, and the buffer its pixels decode into.
     * the widths repeat the editor's graffiti_width */
    unsigned widths[GRAFFITI_SIZES] = {128, 256, 512};
    unsigned short *buffers[GRAFFITI_SIZES] = {
        (unsigned short *)CAPTURE_RECT_A, (unsigned short *)CAPTURE_RECT_B,
        (unsigned short *)CAPTURE_RECT_C};
    options.jpeg = jpeg;
    options.write = write_graffiti_block;
    options.info = 0;
    options.context = buffers[size_index];
    options.tables = 0;
    graffiti_format.width = widths[size_index];
    graffiti_format.height = TAG_HEIGHT;
    if (transparent) {
        graffiti_format.key.alpha = KEY_UNSET;
    } else {
        graffiti_format.key.alpha = KEY_NONE;
    }
    clear_bytes(buffers[size_index],
                widths[size_index] * TAG_HEIGHT * PIXEL_BYTES);
    if (jpeg_read_image(&options) < 0) {
        return -1;
    }
    return 0;
}

/* JpegRead's write callback, which draws one decoded block into the tag */
int write_graffiti_block(JpegBlock *block, void *context)
{
    unsigned short *pixels = context;
    unsigned char color[4];
    unsigned *src;
    int row;
    unsigned short *dst;
    unsigned x, y;
    int prev_x, prev_y;
    unsigned dx, dy;
    unsigned width, height;
    float sx, sy;

    dx = dy = 0;
    sx = (float)graffiti_format.width / block->width;
    sy = (float)graffiti_format.height / block->height;

    /* an image smaller than the tag along an axis keeps its scale there, and
     * is centered */
    if (sx > 1.0F) {
        sx = 1.0F;
        dx = (graffiti_format.width - block->width) * 0.5F;
    }
    if (sy > 1.0F) {
        sy = 1.0F;
        dy = (graffiti_format.height - block->height) * 0.5F;
    }
    width = block->width - block->x;
    height = block->height - block->y;
    if (width >= block->block_width) {
        width = block->block_width;
    }
    if (height >= block->block_height) {
        height = block->block_height;
    }
    src = block->pixels;

    if (graffiti_format.key.alpha == KEY_UNSET) {
        njMemCopy(&graffiti_format.key, src, sizeof(graffiti_format.key));
        graffiti_format.key.alpha = KEY_SET;
    }

    prev_x = prev_y = -1;
    for (y = 0; y < height; ++y) {
        row = (int)((block->y + y) * sy + dy);
        if (prev_y != row) {
            prev_y = row;
            /* @bug the original keeps prev_x from the row before. a block
             * that maps to one column then writes only its first row */
#ifdef NONMATCHING
            prev_x = -1;
#endif
            dst = pixels + row * graffiti_format.width;
            for (x = 0; x < width; ++x) {
                int col = (int)((block->x + x) * sx + dx);
                if (prev_x != col) {
                    prev_x = col;
                    njMemCopy(color, &src[x], 4);
                    if (graffiti_format.key.alpha == KEY_NONE) {
                        dst[col] = GRAFFITI_OPAQUE;
                    } else {
                        int dr = color[CHANNEL_RED] - graffiti_format.key.red;
                        int dg, db;
                        if (dr < 0) {
                            dr = -dr;
                        }
                        dg = color[CHANNEL_GREEN] - graffiti_format.key.green;
                        if (dg < 0) {
                            dg = -dg;
                        }
                        db = color[CHANNEL_BLUE] - graffiti_format.key.blue;
                        if (db < 0) {
                            db = -db;
                        }
                        if ((unsigned)dr <= graffiti_tolerance &&
                            (unsigned)dg <= graffiti_tolerance &&
                            (unsigned)db <= graffiti_tolerance) {
                            dst[col] = 0;
                        } else {
                            dst[col] = GRAFFITI_OPAQUE;
                        }
                    }
                    /* round each channel to ARGB1555's five bits by adding 4,
                     * half a five-bit step. a channel of 252 or more would
                     * carry out of its byte, so it is truncated instead */
                    if (color[CHANNEL_RED] < 252) {
                        color[CHANNEL_RED] += 4;
                    }
                    if (color[CHANNEL_GREEN] < 252) {
                        color[CHANNEL_GREEN] += 4;
                    }
                    if (color[CHANNEL_BLUE] < 252) {
                        color[CHANNEL_BLUE] += 4;
                    }
                    dst[col] |= (color[CHANNEL_RED] & 0xf8) << 7;
                    dst[col] |= (color[CHANNEL_GREEN] & 0xf8) << 2;
                    dst[col] |= (color[CHANNEL_BLUE] & 0xf8) >> 3;
                }
            }
        }
        src += block->block_width;
    }
    return 0;
}
