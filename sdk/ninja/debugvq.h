#include <sg_xpt.h>

/* Ninja's debug font as kmLoadTexture takes it: a 128x128 VQ texture of
 * ARGB1555 texels. codebook holds 2x2 squares of texels. glyphs holds the
 * sixteen squares of each 8x8 glyph, as codebook indexes. the glyphs fill a
 * 16x16 grid by character code, 16 to a row.
 *
 * the grid's glyphs, a glyph's squares and a square's texels are each in
 * twiddled order. a twiddled index interleaves the bits of x and y, y
 * lowest */
struct nj_debug_texture {
    Uint16 codebook[256][4];
    Uint8 glyphs[256][16];
};

extern struct nj_debug_texture _nj_debug_char_;
