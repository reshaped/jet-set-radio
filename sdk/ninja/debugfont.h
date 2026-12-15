/* the 2x2 squares of texels that make up Ninja's debug font, in ARGB1555. T is
 * a transparent texel, and W the white of a face. S is the opaque gray of a
 * shadow, 14 of 31 in each color. a square's name spells its top row, then its
 * bottom row, each from the left */
#define T 0
#define S (0x8000 | (14 << 10) | (14 << 5) | 14)
#define W 0xffff

/* a glyph's 4x4 squares, given row by row, in the twiddled order
 * debugvq.h defines */
#define GLYPH(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p)                  \
    {a, e, b, f, i, m, j, n, c, g, d, h, k, o, l, p}

/* TILE takes a square's codebook index, then its texels in twiddled order. that
 * is the left column from the top, then the right */
#define TT_TT TILE(0, T, T, T, T)
#define ST_TT TILE(1, S, T, T, T)
#define TS_TT TILE(2, T, T, S, T)
#define SS_TT TILE(3, S, T, S, T)
#define TT_ST TILE(4, T, S, T, T)
#define ST_ST TILE(5, S, S, T, T)
#define TS_ST TILE(6, T, S, S, T)
#define SS_ST TILE(7, S, S, S, T)
#define SW_TT TILE(8, S, T, W, T)
#define TW_TT TILE(9, T, T, W, T)
#define ST_WT TILE(10, S, W, T, T)
#define WT_ST TILE(11, W, S, T, T)
#define SS_WT TILE(12, S, W, S, T)
#define WS_ST TILE(13, W, S, S, T)
#define WW_ST TILE(14, W, S, W, T)
#define TS_TS TILE(15, T, T, S, S)
#define ST_TW TILE(16, S, T, T, W)
#define TS_TW TILE(17, T, T, S, W)
#define TW_TS TILE(18, T, T, W, S)
#define SS_TW TILE(19, S, T, S, W)
#define SW_TS TILE(20, S, T, W, S)
#define TT_TW TILE(21, T, T, T, W)
#define SW_TW TILE(22, S, T, W, W)
#define WS_TW TILE(23, W, T, S, W)
#define TW_TW TILE(24, T, T, W, W)
#define WW_TW TILE(25, W, T, W, W)
#define TT_SW TILE(26, T, S, T, W)
#define TT_WS TILE(27, T, W, T, S)
#define ST_SW TILE(28, S, S, T, W)
#define ST_WS TILE(29, S, W, T, S)
#define WT_SS TILE(30, W, S, T, S)
#define SS_SW TILE(31, S, S, S, W)
#define SS_WS TILE(32, S, W, S, S)
#define SW_SS TILE(33, S, S, W, S)
#define WS_SS TILE(34, W, S, S, S)
#define TS_WS TILE(35, T, W, S, S)
#define SS_WW TILE(36, S, W, S, W)
#define SW_SW TILE(37, S, S, W, W)
#define SW_WS TILE(38, S, W, W, S)
#define WS_SW TILE(39, W, S, S, W)
#define WS_WS TILE(40, W, W, S, S)
#define WW_SS TILE(41, W, S, W, S)
#define ST_WW TILE(42, S, W, T, W)
#define WT_SW TILE(43, W, S, T, W)
#define TT_WW TILE(44, T, W, T, W)
#define TS_WW TILE(45, T, W, S, W)
#define TW_SW TILE(46, T, S, W, W)
#define TW_WS TILE(47, T, W, W, S)
#define SW_WW TILE(48, S, W, W, W)
#define WS_WW TILE(49, W, W, S, W)
#define WW_SW TILE(50, W, S, W, W)
#define WW_WS TILE(51, W, W, W, S)
#define TW_WW TILE(52, T, W, W, W)
#define WW_WW TILE(53, W, W, W, W)
