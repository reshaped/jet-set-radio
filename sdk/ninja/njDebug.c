#include <kamui.h>
#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ninja/debugvq.h"
#include "ninja/njkamui.h"
#ifdef DREAMCAST
#include "../../engine/dc/readout.h"
#endif

extern KMVERTEXCONTEXT _nj_context_[NJD_CONTEXT_MAX];

/* a list address maps to SQ_BASE plus its low 26 bits, SQ_OFFSET. SQ_AREA
 * gives its bits 26 to 28 as QACR0 and QACR1 take them */
#define SQ_AREA(ptr) (((ptr) >> 24) & 0x1c)
#define SQ_OFFSET 0x03ffffff
#define SQ_BASE 0xe0000000
#define LIST_TOP 0xfc000000

#define QACR0 (*(Uint32 *)0xff000038)
#define QACR1 (*(Uint32 *)0xff00003c)

#define DEBUG_CONTEXT 4

/* the built-in font texture's width and height, in texels */
#define FONT_SIZE 128

/* njInitPrint's print color, an opaque light gray, and its print size, the
 * pixels a character takes each way */
#define INITIAL_PRINT_COLOR 0xffbfbfbf
#define INITIAL_PRINT_SIZE 8.0F

/* loc as NJM_LOCATION packs it: x in its high 16 bits, y in its low */
#define LOCATION_X(loc) ((Sint16)((loc) >> 16))
#define LOCATION_Y(loc) ((Sint16)(loc))

void njCharacter(Sint16 x, Sint16 y, char c);

static char print_digits[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
                                '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};

static Uint32 print_color;
static Float print_size;
static NJS_TEXSURFACE font;
static Uint32 tex_param;
static Uint32 tsp_param;
static Uint32 global_param;
static Uint32 isp_param;
static Uint32 *print_sq;
static Uint32 list_ptr; /* the translucent list's write pointer at PRINT_OPEN */
static Uint32 sq_area;
static Uint32 list_top;

#ifdef DREAMCAST
static KMVERTEXCONTEXT band_context;
void njInitContext(KMVERTEXCONTEXT *context);
#endif

void njInitPrint(Uint32 *texture, Uint32 size, Uint32 attr)
{
#ifdef DREAMCAST
    /* njInitContext gives band_context Ninja's source-alpha blend and no fog */
    njInitContext(&band_context);
    band_context.ListType = KM_TRANS_POLYGON;
    band_context.ColorType = KM_PACKEDCOLOR;
    band_context.DepthMode = KM_ALWAYS;
    band_context.CullingMode = KM_NOCULLING;
    band_context.bZWriteDisable = TRUE;
    band_context.bUseAlpha = TRUE;
    kmProcessVertexRenderState(&band_context);
#endif
    print_color = INITIAL_PRINT_COLOR;
    print_size = INITIAL_PRINT_SIZE;
    if (texture == NULL) {
#ifdef DREAMCAST
        readout_font(&_nj_debug_char_);
#endif
        kmCreateTextureSurface((PKMSURFACEDESC)&font, FONT_SIZE, FONT_SIZE,
                               KM_TEXTURE_VQ | NJD_TEXFMT_ARGB_1555);
        kmLoadTexture((PKMSURFACEDESC)&font, (PKMDWORD)&_nj_debug_char_, FALSE,
                      FALSE);
    } else {
        kmCreateTextureSurface((PKMSURFACEDESC)&font, size, size, attr);
        kmLoadTexture((PKMSURFACEDESC)&font, texture, FALSE, FALSE);
    }
    _nj_context_[DEBUG_CONTEXT].RenderState =
        KM_PARAMTYPE | KM_LISTTYPE | KM_COLORTYPE | KM_UVFORMAT |
        KM_SHADINGMODE | KM_USESPECULAR | KM_USEALPHA;
#ifdef DREAMCAST
    _nj_context_[DEBUG_CONTEXT].RenderState |= KM_FILTERMODE;
    _nj_context_[DEBUG_CONTEXT].FilterMode = KM_POINT_SAMPLE;
#endif
    _nj_context_[DEBUG_CONTEXT].ParamType = KM_SPRITE;
    _nj_context_[DEBUG_CONTEXT].ListType = KM_TRANS_POLYGON;
    _nj_context_[DEBUG_CONTEXT].ColorType = KM_PACKEDCOLOR;
    _nj_context_[DEBUG_CONTEXT].ShadingMode = KM_TEXTUREFLAT;
    _nj_context_[DEBUG_CONTEXT].pTextureSurfaceDesc = (PKMSURFACEDESC)&font;
    _nj_context_[DEBUG_CONTEXT].bUseSpecular = FALSE;
    _nj_context_[DEBUG_CONTEXT].bUseAlpha = TRUE;
    _nj_context_[DEBUG_CONTEXT].UVFormat = KM_16BITUV;
    kmProcessVertexRenderState(&_nj_context_[DEBUG_CONTEXT]);
    global_param = _nj_context_[DEBUG_CONTEXT].GLOBALPARAMBUFFER;
    isp_param = _nj_context_[DEBUG_CONTEXT].ISPPARAMBUFFER;
    tsp_param = _nj_context_[DEBUG_CONTEXT].TSPPARAMBUFFER;
    tex_param = _nj_context_[DEBUG_CONTEXT].TexturePARAMBUFFER;
}

void njExitPrint(void)
{
    kmFreeTexture((PKMSURFACEDESC)&font);
}

void njPrintSize(Uint16 size)
{
    print_size = size;
}

void njPrintColor(Uint32 c)
{
    print_color = c;
}

#define SQ_PUT(type, value) (*(type *)--print_sq = (value))

/* the font texture is a 16 by 16 grid of glyphs. character c's glyph is at
 * column c % 16 and row c / 16 */
#define FONT_COLUMNS 16
#define FONT_CELL (1.0F / FONT_COLUMNS)
#define CELL_INSET (1.0F / 1024)
#define TEXT_DEPTH 9.0F

void njCharacter(Sint16 x, Sint16 y, char c)
{
    Uint8 ch;
    Sint16 col;
    Sint16 row;
    Float left;
    Float top;
    Float right;
    Float bottom;
    Uint32 u1;
    Uint32 v1;
    Uint32 u2;
    Uint32 v2;

    ch = c;
    col = ch & (FONT_COLUMNS - 1);
    row = ch >> 4;
    left = (col * FONT_CELL) + CELL_INSET;
    top = (row * FONT_CELL) + CELL_INSET;
    right = left + (FONT_CELL - CELL_INSET);
    bottom = top + (FONT_CELL - CELL_INSET);
    /* a sprite's UV word holds the high 16 bits of U's float above those of
     * V's */
    u1 = *(Uint32 *)&left;
    v1 = *(Uint32 *)&top;
    u2 = *(Uint32 *)&right;
    v2 = *(Uint32 *)&bottom;
    u1 &= 0xffff0000;
    v1 >>= 16;
    u2 &= 0xffff0000;
    v2 >>= 16;
    /* the sprite's 16 words go out as two store queues of 8. each queue fills
     * from its last word down, and a prefetch of its first word sends it */
    print_sq += 8;
    SQ_PUT(Float, x + print_size);
    SQ_PUT(Float, TEXT_DEPTH);
    SQ_PUT(Float, y);
    SQ_PUT(Float, x + print_size);
    SQ_PUT(Float, TEXT_DEPTH);
    SQ_PUT(Float, y);
    SQ_PUT(Float, x);
    SQ_PUT(Uint32, KM_VERTEXPARAM_ENDOFSTRIP);
    prefetch(print_sq);
    print_sq += 16;
    SQ_PUT(Uint32, u2 | v2);
    SQ_PUT(Uint32, u2 | v1);
    SQ_PUT(Uint32, u1 | v1);
    print_sq--; /* skip word 12, reserved, between the corners and their UVs */
    SQ_PUT(Float, y + print_size);
    SQ_PUT(Float, x);
    SQ_PUT(Float, TEXT_DEPTH);
    SQ_PUT(Float, y + print_size);
    prefetch(print_sq);
    print_sq += 8;
}

/* the sprite header's words PRINT_OPEN writes, from the global parameter up to
 * the base color. the store queue sends the header's last three words as
 * they stand */
#define HEADER_WORDS 5

/* PRINT_OPEN maps the translucent list's write pointer to the store queues.
 * it sends the sprite header a string's characters share. the header binds
 * the font in place of the texture last set. _nj_current_texture takes -2 for
 * it, so the next texture set loads its parameters again */
#define PRINT_OPEN()                                                           \
    _nj_current_texture = -2;                                                  \
    list_ptr = (Uint32)(&_nj_vertex_buffer_)->pCurrentPtr[KM_TRANS_POLYGON];   \
    list_top = list_ptr & LIST_TOP;                                            \
    sq_area = SQ_AREA(list_ptr);                                               \
    QACR0 = sq_area;                                                           \
    QACR1 = sq_area;                                                           \
    print_sq = (Uint32 *)((list_ptr & SQ_OFFSET) | SQ_BASE);                   \
    print_sq += HEADER_WORDS;                                                  \
    SQ_PUT(Uint32, print_color);                                               \
    SQ_PUT(Uint32, tex_param);                                                 \
    SQ_PUT(Uint32, tsp_param);                                                 \
    SQ_PUT(Uint32, isp_param);                                                 \
    SQ_PUT(Uint32, global_param);                                              \
    prefetch(print_sq);                                                        \
    print_sq += 8;

#define PRINT_CLOSE()                                                          \
    ((&_nj_vertex_buffer_)->pCurrentPtr[KM_TRANS_POLYGON] =                    \
         (Uint32 *)(((Uint32)print_sq & SQ_OFFSET) | list_top))

void njPrintC(Int loc, const char *s)
{
    Sint16 x;
    Sint16 y;
    Sint16 length;
    Sint16 i;

    PRINT_OPEN();
    x = LOCATION_X(loc) * print_size;
    y = LOCATION_Y(loc) * print_size;
    length = strlen(s);
    for (i = 0; i < length; i++) {
        njCharacter(x, y, s[i]);
        x += print_size;
    }
    PRINT_CLOSE();
}

#ifdef DREAMCAST
/* draw box as the readout's band, a filled translucent panel, through
 * band_context and with no 3D flags. the game's own context and flags may hold
 * shadow, punch-through or additive blending. _nj_color_mode_ points at
 * band_mode for the draw. the color mode njDrawPolygon2D sets lands there, not
 * in the game's */
void readout_band(NJS_POINT2COL *box)
{
    KMVERTEXCONTEXT *context = _nj_current_ctx_;
    Uint32 flags = _nj_control_3d_flag_;
    Uint32 *mode = _nj_color_mode_;
    Uint32 band_mode;

    _nj_current_ctx_ = &band_context;
    _nj_control_3d_flag_ = 0;
    _nj_color_mode_ = &band_mode;
    njDrawPolygon2D(box, 4, -1.0F, NJD_FILL | NJD_TRANSPARENT);
    _nj_color_mode_ = mode;
    _nj_control_3d_flag_ = flags;
    _nj_current_ctx_ = context;
}

/* the bit that picks a character's readout glyph. readout_font draws the
 * glyph of character c at c | READOUT_FONT_BIT, in the font's rows 8 to 15 */
#define READOUT_FONT_BIT 0x80

/* print text at pixel (x, y) in the readout's size and color. the game's menus
 * keep their own print size and color across frames, so they go back after */
void readout_print(int x, int y, const char *text, unsigned color)
{
    Float saved_size = print_size;
    Uint32 saved_color = print_color;

    print_size = READOUT_HEIGHT;
    print_color = color;
    PRINT_OPEN();
    for (; *text; ++text, x += READOUT_ADVANCE) {
        if (*text != ' ') {
            njCharacter(x, y, *text | READOUT_FONT_BIT);
        }
    }
    PRINT_CLOSE();
    print_size = saved_size;
    print_color = saved_color;
}
#endif

void njPrintD(Int loc, Int val, Int digit)
{
    Int d = 0;
    Sint16 x;
    Sint16 y;

    PRINT_OPEN();
    x = LOCATION_X(loc) * print_size;
    y = LOCATION_Y(loc) * print_size;
    if (val < 0) {
        njCharacter(x, y, '-');
        val = -val;
        x += print_size;
    }
    for (; digit > 0; digit--) {
        switch (digit) {
        case 1:
            d = val % 10;
            break;
        case 2:
            d = val / 10;
            val -= d * 10;
            break;
        case 3:
            d = val / 100;
            val -= d * 100;
            break;
        case 4:
            d = val / 1000;
            val -= d * 1000;
            break;
        case 5:
            d = val / 10000;
            val -= d * 10000;
            break;
        case 6:
            d = val / 100000;
            val -= d * 100000;
            break;
        case 7:
            d = val / 1000000;
            val -= d * 1000000;
            break;
        case 8:
            d = val / 10000000;
            val -= d * 10000000;
            break;
        case 9:
            d = val / 100000000;
            val -= d * 100000000;
            break;
        default:
            d = val / 1000000000;
            val -= d * 1000000000;
            break;
        }
        /* d passes 9 only in the leading place, when val has more digits than
         * digit. that place then shows 0 */
        if (d > 9) {
            d = 0;
        }
        njCharacter(x, y, '0' + d);
        x += print_size;
    }
    PRINT_CLOSE();
}

void njPrintB(Int loc, Uint32 val, Int digit)
{
    Sint16 x;
    Sint16 y;
    Int i;

    PRINT_OPEN();
    x = LOCATION_X(loc) * print_size;
    y = LOCATION_Y(loc) * print_size;
    for (i = digit - 1; i >= 0; i--) {
        njCharacter(x, y, '0' + ((val >> i) & 1));
        x += print_size;
    }
    PRINT_CLOSE();
}

void njPrintH(Int loc, Uint32 val, Int digit)
{
    Sint16 x;
    Sint16 y;
    Int d;
    Int i;

    PRINT_OPEN();
    x = LOCATION_X(loc) * print_size;
    y = LOCATION_Y(loc) * print_size;
    for (i = digit - 1; i >= 0; i--) {
        d = (val >> (i * (Uint32)4)) & 0xf;
        njCharacter(x, y, print_digits[d]);
        x += print_size;
    }
    PRINT_CLOSE();
}

#define PRINT_DECIMALS 5
#define PRINT_BUFFER 20

void njPrintF(Int loc, Float val, Int digit)
{
    char buf[PRINT_BUFFER];
    Sint16 x;
    Sint16 y;
    Int length;
    Int point;
    Int pad;
    Int padded;
    Int i;

    PRINT_OPEN();
    x = LOCATION_X(loc) * print_size;
    y = LOCATION_Y(loc) * print_size;
    if (val < 0.0F) {
        njCharacter(x, y, '-');
        val *= -1.0F;
        x += print_size;
    }
    sprintf(buf, "%0.*f", PRINT_DECIMALS, val);
    length = strlen(buf);
    for (point = 0; point < length; point++) {
        if (buf[point] == '.') {
            break;
        }
    }
    pad = digit - point;
    padded = length + pad;
    /* the copy's first write, the string's NUL, lands at buf[digit +
     * PRINT_DECIMALS + 1]. it stays in buf for a digit up to PRINT_BUFFER -
     * PRINT_DECIMALS - 2, which is 13. a digit below val's count of integer
     * digits makes pad negative, and the copy then writes before buf */
    for (i = padded; i >= pad; i--) {
        buf[i] = buf[length--];
    }
    for (i = 0; i < pad; i++) {
        buf[i] = '0';
    }
    for (i = 0; i < padded; i++) {
        njCharacter(x, y, buf[i]);
        x += print_size;
    }
    PRINT_CLOSE();
}

void njPrint(Int loc, const char *fmt, ...)
{
    char buf[128];
    va_list args;

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    njPrintC(loc, buf);
}
