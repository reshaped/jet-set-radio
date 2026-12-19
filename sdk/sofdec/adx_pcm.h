#ifndef ADX_PCM_H
#define ADX_PCM_H

#include <sofdec.h>
#if defined(__sh__) && defined(__GNUC__)
#include <sh4zam/shz_scalar.h>
#endif

/* FTRC saturates outside the signed 32-bit range, where a cast to int
 * would have undefined behavior. The high half is the PCM sample. */
static inline Sint16 adx_q16_to_pcm(Float x)
{
#if defined(__sh__) && defined(__GNUC__)
    Sint32 sample;
    __asm__("ftrc %1,%0" : "=y"(sample) : "f"(x));
    return (Sint16)(sample >> 16);
#else
    if (x >= 2147483648.0F) {
        return 32767;
    }
    if (x <= -2147483648.0F) {
        return -32768;
    }
    return (Sint16)((int)x >> 16);
#endif
}

/* Keep the two FMACs in order. The predictor feeds back into the next
 * sample, so even a small rounding difference accumulates. */
static inline Float adx_predict(Float c0, Float c1, Float newer, Float older,
                                Float delta)
{
#if defined(__sh__) && defined(__GNUC__)
    Float first = shz_fmaf(c0, newer, shz_opaquef(delta));
    return shz_fmaf(c1, older, shz_opaquef(first));
#else
    return c0 * newer + c1 * older + delta;
#endif
}

/* Each byte advances the predictor twice, high nibble first. Keep both
 * samples in Q16 across blocks and clip only the PCM output. */
static inline void adx_block(const Uint8 *codes, Sint16 *out, Float scale,
                             Float c0, Float c1, Float *newer, Float *older)
{
    Float last = *newer;
    Float prev = *older;
    int i;

    for (i = 0; i < ADXT_BLK_SMPL / 2; ++i) {
        Uint32 code = codes[i];
        prev = adx_predict(c0, c1, last, prev, scale * AdxQtblFloat0[code]);
        last = adx_predict(c0, c1, prev, last, scale * AdxQtblFloat1[code]);
        out[2 * i] = adx_q16_to_pcm(prev);
        out[2 * i + 1] = adx_q16_to_pcm(last);
    }
    *newer = last;
    *older = prev;
}

#endif
