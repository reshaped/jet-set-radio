#ifndef JGR_GRAFFITI_JPEG_H
#define JGR_GRAFFITI_JPEG_H

/* both calls need the workspace that jpeg_set_work registers */

/* write a JPEG_420 image of width by height pixels to output, which holds
 * capacity bytes. a pixel holds 4-bit red, green and blue in its low 12 bits.
 * its high 4 bits are ignored. width and height must be multiples of 16, since
 * an edge block gets no padding. each must fit in 16 bits. it returns the
 * JPEG's size in bytes, or -1 if it passes capacity or the encoder fails */
int encode_graffiti_jpeg(unsigned char *output, unsigned short *pixels,
                         unsigned width, unsigned height, int capacity);
/* decode jpeg as ARGB1555 into the buffer graffiti_pixel_buffers holds for
 * size_index, GRAFFITI_SMALL to GRAFFITI_XLARGE. it clears the buffer first,
 * so jpeg must lie outside it. an axis longer than the tag's is scaled down
 * to it, and a shorter one is centered. with transparent clear, every pixel
 * decoded is opaque. with it set, the first pixel decoded is the color key. a
 * pixel within graffiti_tolerance of the key on all three channels is then
 * transparent. it returns 0, or -1 if the JPEG reader fails, which can leave
 * part of an image */
int decode_graffiti_jpeg(void *jpeg, int size_index, int transparent);

#endif
