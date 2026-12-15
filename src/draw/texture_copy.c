#include "draw/texture_region.h"

void copy_texture_nonzero(TextureList *dest, unsigned dest_index,
                          TextureList *source, unsigned source_index, float x0,
                          float y0, float x1, float y1)
{
    TextureInfo *src = TEXTURE_AT(source->textures, source_index)->filename;
    TextureInfo *dst = TEXTURE_AT(dest->textures, dest_index)->filename;
    unsigned short *out;
    unsigned short *in;
    unsigned width;
    unsigned height;
    unsigned y, x;
    unsigned left, top, right, bottom;

    width = TEXINFO_WIDTH(src);
    height = TEXINFO_HEIGHT(src);
    in = TEXINFO_PIXELS(src);
    out = TEXINFO_PIXELS(dst);

    left = REGION_LOW(x0, x1, width);
    top = REGION_LOW(y0, y1, height);
    right = REGION_HIGH(x0, x1, width);
    bottom = REGION_HIGH(y0, y1, height);

    for (y = top; y < bottom; ++y) {
        for (x = left; x < right; ++x) {
            if (in[x + y * width]) {
                out[x + y * width] = in[x + y * width];
            }
        }
    }
}

/* copy_texture_region's loops are written as the original's code runs them. the
 * passes these pragmas turn off could reshape them. each row copies two pixels
 * a pass while more than two remain. it then copies the rest one at a time. the
 * goto puts the remainder loop's setup after the return, where the original's
 * code has it */
#pragma opt_unroll_loops off
#pragma opt_loop_invariants off
#pragma opt_strength_reduction off

void copy_texture_region(TextureList *dest, unsigned dest_index,
                         TextureList *source, unsigned source_index, float x0,
                         float y0, float x1, float y1)
{
    TextureInfo *src = TEXTURE_AT(source->textures, source_index)->filename;
    TextureInfo *dst = TEXTURE_AT(dest->textures, dest_index)->filename;
    unsigned y, x;
    unsigned width;
    unsigned left, top, right, bottom;
    unsigned tail_pos, pair_limit, pos, row, span;
    unsigned short *out, *in;
    unsigned height;

    width = TEXINFO_WIDTH(src);
    height = TEXINFO_HEIGHT(src);
    in = TEXINFO_PIXELS(src);
    out = TEXINFO_PIXELS(dst);

    left = REGION_LOW(x0, x1, width);
    top = REGION_LOW(y0, y1, height);
    right = REGION_HIGH(x0, x1, width);
    bottom = REGION_HIGH(y0, y1, height);

    y = top;
    if (y < bottom) {
        row = y * width;
        span = right - left;
        do {
            pair_limit = right - 2;
            x = left;
            if (x < right) {
                if (span > 2) {
                    pos = x + row;
                    do {
                        out[pos] = in[pos];
                        out[x + 1 + row] = in[x + 1 + row];
                        x += 2;
                        pos += 2;
                    } while (x < pair_limit);
                }
                goto remainder;
                do {
                    out[tail_pos] = in[tail_pos];
                    ++tail_pos;
                    ++x;
                test_tail:;
                } while (x < right);
            }
            ++y;
            row += width;
        } while (y < bottom);
        return;
    remainder:
        tail_pos = x + row;
        goto test_tail;
    }
}
