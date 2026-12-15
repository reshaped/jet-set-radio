#ifndef JGR_GLYPH_UV_H
#define JGR_GLYPH_UV_H

#include "text/glyphs.h"

static inline void set_half_width_glyph(Sprite *glyph, int x, int y, float sx,
                                        float sy, unsigned color)
{
    glyph->flags = GLYPH_SPRITE_FLAGS;
    glyph->x = x;
    glyph->y = y;
    glyph->width = current_font->width * sx / 2.0F;
    glyph->height = current_font->height * sy;
    glyph->angle = 0;
    glyph->priority = GLYPH_HALF_PRIORITY;
    glyph->pivot_x = glyph->pivot_y = 0.5F;
    glyph->colors[0] = color;
    glyph->colors[1] = color;
    glyph->colors[2] = color;
    glyph->colors[3] = color;
}

#ifdef __MWERKS__
#include "task/stack.h"
/* CodeWarrior inlines calls up to eight deep from here. the helpers' asm
 * then lands in the caller's own code */
#pragma inline_depth(8)

/* set_##name(glyph, code) has name write code's texture coordinates to
 * glyph's u0, v0, u1 and v1. this arm pushes &glyph->v1, name's one stack
 * argument, by hand. the push comes before name's address loads, as in the
 * original */
/* clang-format off */
#define GLYPH_UV_CALL(name, type)                                     \
    static inline void set_##name(Sprite *glyph, type code)           \
    {                                                                 \
        typedef void (*UvCall)(type, float *, float *, float *);      \
        register UvCall fn;                                           \
        push_int_argument((int)&glyph->v1);                           \
        asm { MOV.L name, fn }                                        \
        fn(code, &glyph->u0, &glyph->v0, &glyph->u1);                 \
        pop_argument();                                               \
    }
/* clang-format on */
#else
#define GLYPH_UV_CALL(name, type)                                              \
    static inline void set_##name(Sprite *glyph, type code)                    \
    {                                                                          \
        name(code, &glyph->u0, &glyph->v0, &glyph->u1, &glyph->v1);            \
    }
#endif

GLYPH_UV_CALL(ascii_uv, unsigned char)
GLYPH_UV_CALL(latin_uv, unsigned char)
GLYPH_UV_CALL(symbol_uv, unsigned short)
#undef GLYPH_UV_CALL

#endif
