#define PACKED_COLOR

#if defined(ENVIRONMENT) && defined(DOUBLE_SIDED)
#define CLIP_TEXTURE njCnkSimpleTextureD8EnvDbNearClip
#elif defined(ENVIRONMENT)
#define CLIP_TEXTURE njCnkSimpleTextureD8EnvNearClip
#elif defined(DOUBLE_SIDED)
#define CLIP_TEXTURE njCnkSimpleTextureD8DbNearClip
#else
#define CLIP_TEXTURE njCnkSimpleTextureD8NearClip
#endif

/* blend the packed ARGB colors that in[j].member and in[i].member hold, by t,
 * into out[n].member. the blend takes one 8-bit channel at a time. member is
 * a Float field that holds a color's bits, read and written through Uint32
 * pointers */
#define INTERPOLATE_ARGB(member)                                               \
    {                                                                          \
        color = *(Uint32 *)&in[j].member;                                      \
        a0 = (color >> 24) & 0xff;                                             \
        r0 = (color >> 16) & 0xff;                                             \
        g0 = (color >> 8) & 0xff;                                              \
        b0 = color & 0xff;                                                     \
        color = *(Uint32 *)&in[i].member;                                      \
        a1 = (color >> 24) & 0xff;                                             \
        r1 = (color >> 16) & 0xff;                                             \
        g1 = (color >> 8) & 0xff;                                              \
        b1 = color & 0xff;                                                     \
        alpha = a0 + t * (a1 - a0);                                            \
        red = r0 + t * (r1 - r0);                                              \
        green = g0 + t * (g1 - g0);                                            \
        blue = b0 + t * (b1 - b0);                                             \
        color = ((Uint32)alpha << 24) | ((Uint32)red << 16) |                  \
                ((Uint32)green << 8) | (Uint32)blue;                           \
        *(Uint32 *)&out[n].member = color;                                     \
    }

#include "ninja/njcnksimpletexnear.h"
