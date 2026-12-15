#include "ninja/njcnkbuf.h"

#define CLAMP(x)                                                               \
    do {                                                                       \
        if (x < 0.0F) {                                                        \
            x = 0.0F;                                                          \
        } else if (x > 1.0F) {                                                 \
            x = 1.0F;                                                          \
        }                                                                      \
    } while (0)

/* the largest value of an eight-bit channel, which a channel of 1 packs to */
#define CHANNEL_MAX 255.0F

Uint32 njRgbPack(NJS_ARGB *color)
{
    Float *p = (Float *)color;
    register Float a, r, g, b;
    register Uint32 alpha, red, green, blue;

    a = *p++;
    r = *p++;
    g = *p++;
    b = *p;
    CLAMP(a);
    CLAMP(r);
    CLAMP(g);
    CLAMP(b);
    alpha = (Int)(a * CHANNEL_MAX);
    red = (Int)(r * CHANNEL_MAX);
    green = (Int)(g * CHANNEL_MAX);
    blue = (Int)(b * CHANNEL_MAX);
    return (alpha << 24) | (red << 16) | (green << 8) | blue;
}

/* the scale from an 8-bit color channel to a float one, a little more than
 * 1/255. a channel of 255 adds just over 1 */
#define COLOR_SCALE 0.00392157F

#define ADD_COLOR(c)                                                           \
    do {                                                                       \
        *p++ += ((c) >> 24) * COLOR_SCALE;                                     \
        *p++ += (((c) >> 16) & 255) * COLOR_SCALE;                             \
        *p++ += (((c) >> 8) & 255) * COLOR_SCALE;                              \
        *p++ += ((c) & 255) * COLOR_SCALE;                                     \
    } while (0)

void njRgbAdd1(Uint32 color, NJS_ARGB *out)
{
    register Float *p = (Float *)out;

    ADD_COLOR(color);
}

void njRgbAdd2(Uint32 diffuse, Uint32 specular, NJS_ARGB *out)
{
    register Float *p = (Float *)out;

    ADD_COLOR(diffuse);
    ADD_COLOR(specular);
}
