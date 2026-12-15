#include "ninja/debugvq.h"
#include "ninja/debugfont.h"

/* the font's 54 squares fill codebook entries 0 to 53, and the rest stay 0 */
struct nj_debug_texture _nj_debug_char_ = {
    {
#define TILE(index, a, b, c, d) {a, b, c, d}
        TT_TT, ST_TT, TS_TT, SS_TT, TT_ST, ST_ST, TS_ST, SS_ST, SW_TT,
        TW_TT, ST_WT, WT_ST, SS_WT, WS_ST, WW_ST, TS_TS, ST_TW, TS_TW,
        TW_TS, SS_TW, SW_TS, TT_TW, SW_TW, WS_TW, TW_TW, WW_TW, TT_SW,
        TT_WS, ST_SW, ST_WS, WT_SS, SS_SW, SS_WS, SW_SS, WS_SS, TS_WS,
        SS_WW, SW_SW, SW_WS, WS_SW, WS_WS, WW_SS, ST_WW, WT_SW, TT_WW,
        TS_WW, TW_SW, TW_WS, SW_WW, WS_WW, WW_SW, WW_WS, TW_WW, WW_WW,
#undef TILE
    },
    {
#define TILE(index, a, b, c, d) index
#include "ninja/debugglyphs.inc"
    }};
