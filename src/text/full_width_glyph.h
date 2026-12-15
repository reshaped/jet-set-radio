#ifndef JGR_FULL_WIDTH_GLYPH_H
#define JGR_FULL_WIDTH_GLYPH_H

#include "text/glyphs.h"

#ifdef __MWERKS__
#include "system/member_offset.h"
/* CodeWarrior inlines calls up to eight deep from here. the helpers' asm
 * then lands in the caller's own code */
#pragma inline_depth(8)

/* glyph_##field(glyph) returns &glyph->field. this arm forms the address in
 * reg, as the original does. the enum makes the field's offset a constant
 * that ADD can take */
/* clang-format off */
#define GLYPH_FIELD(field, reg)                                            \
    static inline float *glyph_##field(register Sprite *glyph)             \
    {                                                                     \
        enum { offset = MEMBER_OFFSET(Sprite, field) };                    \
        register float *address;                                          \
        asm { MOV glyph, reg }                                            \
        asm { ADD offset, reg }                                           \
        asm { MOV reg, address }                                          \
        return address;                                                    \
    }
/* clang-format on */

/* current_font, loaded through R2 and R0 as the original loads it */
static inline Font *glyph_font(void)
{
    register Font *font;
    /* clang-format off */
    asm {
        MOV.L current_font, R2
        MOV.L @R2, R0
        MOV R0, font
    }
    /* clang-format on */
    return font;
}
#else
#define GLYPH_FIELD(field, reg)                                                \
    static inline float *glyph_##field(Sprite *glyph)                          \
    {                                                                          \
        return &glyph->field;                                                  \
    }
#define glyph_font() current_font
#endif

GLYPH_FIELD(x, R2)
GLYPH_FIELD(width, R3)
GLYPH_FIELD(v1, R2)
GLYPH_FIELD(pivot_x, R3)
/* make_kanji forms the addresses of height and pivot_y in other registers
 * than make_kana does */
#ifdef KANJI_GLYPH
GLYPH_FIELD(height, R6)
GLYPH_FIELD(pivot_y, R5)
#else
GLYPH_FIELD(height, R5)
GLYPH_FIELD(pivot_y, R4)
#endif
#undef GLYPH_FIELD

static inline void set_full_width_glyph(Sprite *glyph, int x, int y, float sx,
                                        float sy, unsigned color)
{
    float width, height;

    glyph->flags = GLYPH_SPRITE_FLAGS;
    *glyph_x(glyph) = x;
    glyph->y = y;
    width = glyph_font()->width;
    *glyph_width(glyph) = width * sx;
    height = glyph_font()->height;
    *glyph_height(glyph) = height * sy;
    glyph->angle = 0;
    glyph->priority = 0;
    *glyph_pivot_x(glyph) = *glyph_pivot_y(glyph) = 0.5F;
    glyph->colors[0] = color;
    glyph->colors[1] = color;
    glyph->colors[2] = color;
    glyph->colors[3] = color;
}

#endif
