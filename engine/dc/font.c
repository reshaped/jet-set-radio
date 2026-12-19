#include <stddef.h>
#include "readout.h"

/* each glyph's five columns, its left first, with the top row in bit 0. a
 * glyph's 8 by 8 cell keeps its last row and its last three columns clear.
 * readout_print draws each cell 16 pixels square, READOUT_ADVANCE pixels or 6
 * texels after the last. so one clear column parts each glyph from the next */
static const unsigned char face[][5] = {
    ['('] = {0, 0x1c, 0x22, 0x41, 0},
    [')'] = {0, 0x41, 0x22, 0x1c, 0},
    ['+'] = {0x08, 0x08, 0x3e, 0x08, 0x08},
    ['-'] = {0x08, 0x08, 0x08, 0x08, 0x08},
    ['.'] = {0, 0, 0x60, 0x60, 0},
    ['/'] = {0x60, 0x10, 0x08, 0x04, 0x03},
    ['0'] = {0x3e, 0x51, 0x49, 0x45, 0x3e},
    ['1'] = {0, 0x42, 0x7f, 0x40, 0},
    ['2'] = {0x62, 0x51, 0x49, 0x49, 0x46},
    ['3'] = {0x22, 0x41, 0x49, 0x49, 0x36},
    ['4'] = {0x18, 0x14, 0x12, 0x7f, 0x10},
    ['5'] = {0x27, 0x45, 0x45, 0x45, 0x39},
    ['6'] = {0x3e, 0x49, 0x49, 0x49, 0x32},
    ['7'] = {1, 1, 0x71, 9, 7},
    ['8'] = {0x36, 0x49, 0x49, 0x49, 0x36},
    ['9'] = {0x26, 0x49, 0x49, 0x49, 0x3e},
    [':'] = {0, 0x36, 0x36, 0, 0},
    ['A'] = {0x7e, 9, 9, 9, 0x7e},
    ['B'] = {0x7f, 0x49, 0x49, 0x49, 0x36},
    ['C'] = {0x3e, 0x41, 0x41, 0x41, 0x22},
    ['D'] = {0x7f, 0x41, 0x41, 0x22, 0x1c},
    ['E'] = {0x7f, 0x49, 0x49, 0x49, 0x41},
    ['F'] = {0x7f, 9, 9, 9, 1},
    ['G'] = {0x3e, 0x41, 0x49, 0x49, 0x7a},
    ['H'] = {0x7f, 8, 8, 8, 0x7f},
    ['I'] = {0, 0x41, 0x7f, 0x41, 0},
    ['J'] = {0x20, 0x40, 0x41, 0x3f, 1},
    ['K'] = {0x7f, 8, 0x14, 0x22, 0x41},
    ['L'] = {0x7f, 0x40, 0x40, 0x40, 0x40},
    ['M'] = {0x7f, 2, 0x0c, 2, 0x7f},
    ['N'] = {0x7f, 4, 8, 0x10, 0x7f},
    ['O'] = {0x3e, 0x41, 0x41, 0x41, 0x3e},
    ['P'] = {0x7f, 9, 9, 9, 6},
    ['Q'] = {0x3e, 0x41, 0x51, 0x21, 0x5e},
    ['R'] = {0x7f, 9, 0x19, 0x29, 0x46},
    ['S'] = {0x26, 0x49, 0x49, 0x49, 0x32},
    ['T'] = {1, 1, 0x7f, 1, 1},
    ['U'] = {0x3f, 0x40, 0x40, 0x40, 0x3f},
    ['V'] = {0x1f, 0x20, 0x40, 0x20, 0x1f},
    ['W'] = {0x7f, 0x20, 0x18, 0x20, 0x7f},
    ['X'] = {0x63, 0x14, 8, 0x14, 0x63},
    ['Y'] = {3, 4, 0x78, 4, 3},
    ['Z'] = {0x61, 0x51, 0x49, 0x45, 0x43},
};

/* return the twiddled index of x, y, each below 16, as the PowerVR orders
 * texels. the bits of y and x alternate, y's in the lower place of each
 * pair */
static unsigned twiddle(unsigned x, unsigned y)
{
    unsigned i = 0;
    for (unsigned bit = 0; bit < 4; ++bit) {
        i |= ((y >> bit & 1) | (x >> bit & 1) << 1) << (2 * bit);
    }
    return i;
}

/* the debug font is a VQ texture. its codebook holds squares of 2 by 2
 * texels, and a glyph is 16 codebook indices. the font's own squares fill the
 * codebook's first 54 entries. the readout's take the SQUARE_PATTERNS entries
 * from READOUT_FIRST_ENTRY. each holds one way to make SQUARE_TEXELS texels
 * clear or white */
#define SQUARE_PATTERNS 16
#define SQUARE_TEXELS 4

void readout_font(struct nj_debug_texture *font)
{
    for (unsigned pattern = 0; pattern < SQUARE_PATTERNS; ++pattern) {
        for (unsigned i = 0; i < SQUARE_TEXELS; ++i) {
            font->codebook[READOUT_FIRST_ENTRY + pattern][i] =
                pattern & (1 << i) ? 0xffff : 0;
        }
    }
    /* Populate both the standard ASCII half (0..127) for njPrint/njPrintC
     * and the readout half (0x80..0xff) for readout_print. */
    for (unsigned half = 0; half <= 8; half += 8) {
        for (unsigned code = 32; code < 127; ++code) {
            unsigned lookup = (code >= 'a' && code <= 'z') ? (code - 32) : code;
            const unsigned char *glyph =
                (lookup < sizeof(face) / sizeof(face[0])) ? face[lookup] : NULL;
            unsigned char *squares =
                font->glyphs[twiddle(code & 15, (code >> 4) | half)];
            for (unsigned x = 0; x < 8; x += 2) {
                unsigned a = (glyph && x < 5) ? glyph[x] : 0;
                unsigned b = (glyph && x < 4) ? glyph[x + 1] : 0;
                for (unsigned y = 0; y < 8; y += 2) {
                    unsigned pattern = (a >> y & 3) | ((b >> y & 3) << 2);
                    squares[twiddle(x / 2, y / 2)] =
                        READOUT_FIRST_ENTRY + pattern;
                }
            }
        }
    }
}
