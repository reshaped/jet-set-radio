#include "hud/digits.h"

static char glyphs[11][3];

DigitSet fullwidth_numbers = {{glyphs[0], glyphs[1], glyphs[2], glyphs[3],
                               glyphs[4], glyphs[5], glyphs[6], glyphs[7],
                               glyphs[8], glyphs[9], glyphs[10]}};

static char glyphs[11][3] = {"\x82\x4f", "\x82\x50", "\x82\x51", "\x82\x52",
                             "\x82\x53", "\x82\x54", "\x82\x55", "\x82\x56",
                             "\x82\x57", "\x82\x58", "\x81\x7c"};
