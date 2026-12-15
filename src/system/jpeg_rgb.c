#pragma optimization_level 0
#include "system/jpeg_codec.h"

short jpeg_blocks[JPEG_BLOCK_COUNT][JPEG_COEFFICIENTS];
short jpeg_planes[JPEG_CHANNELS][JPEG_TILE_SIDE][JPEG_TILE_SIDE];
unsigned jpeg_pixels[JPEG_TILE_SIDE * JPEG_TILE_SIDE];

/* the coefficients are JFIF's. Cb and Cr come centered on 0 rather than on
 * 128, as jpeg_upsample leaves them */
void jpeg_to_rgb(JpegDecoder *decoder, unsigned width, unsigned height)
{
    unsigned *pixels = jpeg_pixels;
    unsigned y;
    for (y = 0; y < height; ++y) {
        unsigned *volatile out;
        unsigned x;
        volatile unsigned y_row = y;
        short *luma = jpeg_planes[JPEG_Y][y_row];
        volatile unsigned cb_row = y;
        short *cb = jpeg_planes[JPEG_CB][cb_row];
        volatile unsigned cr_row = y;
        short *cr = jpeg_planes[JPEG_CR][cr_row];

        out = pixels;
        for (x = 0; x < width; ++x) {
            float Y, Cb, Cr;
            int r, g, b;
            short *volatile py, *volatile pcb, *volatile pcr;
            unsigned *volatile dst;
            py = luma;
            luma = py + 1;
            Y = *py;
            pcb = cb;
            cb = pcb + 1;
            Cb = *pcb;
            pcr = cr;
            cr = pcr + 1;
            Cr = *pcr;
            r = Y + Cr * 1.402F;
            g = Y + Cb * -0.34414F + Cr * -0.71414F;
            b = Y + Cb * 1.772F;
            if (r > 255) {
                r = 255;
            }
            if (r < 0) {
                r = 0;
            }
            if (g > 255) {
                g = 255;
            }
            if (g < 0) {
                g = 0;
            }
            if (b > 255) {
                b = 255;
            }
            if (b < 0) {
                b = 0;
            }
            dst = out;
            out = dst + 1;
            *dst = (r << 16) | (g << 8) | b;
        }
        {
            volatile unsigned stride = width;
            pixels += stride;
        }
    }
}
