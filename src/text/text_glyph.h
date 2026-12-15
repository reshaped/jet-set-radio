#ifndef JGR_TEXT_GLYPH_H
#define JGR_TEXT_GLYPH_H

#include "text/glyphs.h"
#include "text/text.h"

#ifdef __MWERKS__
#include "task/stack.h"
/* CodeWarrior inlines calls up to eight deep from here. the helpers' asm
 * then lands in the caller's own code */
#pragma inline_depth(8)

/* a glyph builder as name##_call() returns it, without its last argument.
 * BUILD_GLYPH pushes color, the one stack argument, by hand */
typedef void (*GlyphBuilder)(Sprite *, int, int, float, unsigned short, float,
                             float);

/* clang-format off */
#define GLYPH_BUILDER(name)                                           \
    static inline GlyphBuilder name##_call(void)                      \
    {                                                                 \
        register GlyphBuilder fn;                                     \
        asm { MOV.L name, fn }                                        \
        return fn;                                                    \
    }
/* clang-format on */

GLYPH_BUILDER(make_ascii)
GLYPH_BUILDER(make_latin)
GLYPH_BUILDER(make_symbol)
GLYPH_BUILDER(make_kana)
GLYPH_BUILDER(make_kanji)
#undef GLYPH_BUILDER

/* call builder name with the arguments after it, each evaluated once. this
 * arm pushes color before it evaluates sprite, as the original does. the
 * other arm leaves the order to the compiler, so no argument may depend on
 * another's side effects */
#define BUILD_GLYPH(name, sprite, x, y, depth, code, sx, sy, color)            \
    do {                                                                       \
        Sprite *target;                                                        \
        push_int_argument((int)(color));                                       \
        target = (sprite);                                                     \
        name##_call()(target, x, y, depth, code, sx, sy);                      \
        pop_argument();                                                        \
    } while (0)
#else
#define BUILD_GLYPH(name, sprite, x, y, depth, code, sx, sy, color)            \
    name(sprite, x, y, depth, code, sx, sy, color)
#endif

/* the value of digit c. the add of a local -'0' is the original's */
static inline unsigned char color_digit(char c)
{
    int bias = -'0';
    return c + bias;
}

#endif
