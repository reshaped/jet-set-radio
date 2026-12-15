#pragma optimization_level 0
#include "system/jpeg_codec.h"

/* the coefficients are JFIF's. Cb and Cr center on 0 rather than on JFIF's
 * 128. jpeg_downsample later centers Y on 0 too */
void jpeg_rgb_to_ycbcr(JpegEncoder *encoder, unsigned width, unsigned height)
{
    unsigned *source = jpeg_pixels;
    unsigned i, j;
    for (i = 0; i < height; ++i) {
        unsigned *pixel = source;
        volatile unsigned y_row = i;
        short *y = jpeg_planes[JPEG_Y][y_row];
        volatile unsigned cb_row = i;
        short *cb = jpeg_planes[JPEG_CB][cb_row];
        volatile unsigned cr_row = i;
        short *cr = jpeg_planes[JPEG_CR][cr_row];
        for (j = 0; j < width; ++j) {
            unsigned *volatile src;
            short *volatile py, *volatile pcb, *volatile pcr;
            int color;
            float r, g, b;

            src = pixel;
            pixel = src + 1;
            color = *src;
            r = (color >> 16) & 255;
            g = (color >> 8) & 255;
            b = color & 255;
            py = y;
            y = py + 1;
            *py = r * 0.299F + g * 0.587F + b * 0.114F;
            pcb = cb;
            cb = pcb + 1;
            *pcb = r * -0.16874F + g * -0.33126F + b * 0.5F;
            pcr = cr;
            cr = pcr + 1;
            *pcr = r * 0.5F + g * -0.41869F + b * -0.08131F;
        }
        {
            volatile unsigned pitch = width;
            source += pitch;
        }
    }
}
