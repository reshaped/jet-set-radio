/* ADX mono decoder, in floating point as adx_dcda.c's stereo decoder is */
#include <sg_xpt.h>
#include <sofdec.h>
#ifdef NONMATCHING
#include "adx_pcm.h"
#endif

/* a block: a big-endian halfword scale, then 32 4-bit codes, two to a byte,
 * high code first. the decoder reads every block so, whatever the header's
 * blklen and bps */
#define BLOCK_CODES 32
/* the scale's top bit ends the stream, and its low 13 bits are the gain
 * less one */
#define SCALE_END 0x8000
#define SCALE_MASK 0x1fff

/* the halfword w with its bytes swapped, as the result's low 16 bits. its
 * users drop the bits above them */
#define BIG_HALF(w) ((((w) >> 8) & 0xff) | (((w) << 8) & ~0xff))

/* a float sample is the 16-bit sample times SAMPLE_ONE, 1 << SAMPLE_SHIFT */
#define SAMPLE_SHIFT 16
#define SAMPLE_ONE 65536.0F
/* k0 and k1 count 1/COEF_ONE units. COEF_SHIFT more bits make them count
 * 1/SAMPLE_ONE units */
#define COEF_SHIFT 4
#define COEF_ONE 4096.0F

/* decode nblk blocks at ibuf into BLOCK_CODES samples each at obuf, as
 * ADX_DecodeSteFloat decodes a channel. a block whose scale has SCALE_END stops
 * the decoder before it. it returns the blocks decoded. delay is the two
 * samples before the first, newest first. it gets the last two decoded, unless
 * SCALE_END stopped the decoder */
Sint32 ADX_DecodeMono2(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *delay,
                       Sint16 k0, Sint16 k1)
{
#ifdef NONMATCHING
    /* the original's (int)x is FTRC, which saturates past int's range,
     * where C leaves the conversion undefined. the port's adx_q16_to_pcm
     * saturates as FTRC does */
    const Uint8 *__restrict in = (const Uint8 *)ibuf;
    Sint16 *__restrict out = obuf;
    const float *__restrict qtbl = AdxQtblFloat;
    float newer = (float)delay[0] * SAMPLE_ONE;
    float older = (float)delay[1] * SAMPLE_ONE;
    float c0 = (float)k0 * (1.0F / COEF_ONE);
    float c1 = (float)k1 * (1.0F / COEF_ONE);
    Sint32 blk;

    for (blk = 0; blk < nblk; blk++) {
        Uint32 header = ((Uint32)in[0] << 8) | in[1];
        float scale;
        Sint32 j;

        if (header & SCALE_END) {
            return blk;
        }
        scale = (float)((header & SCALE_MASK) + 1);
        in += 2;
        for (j = 0; j < BLOCK_CODES; j += 2) {
            Uint32 code = *in++;
            float x;

            x = (c0 * newer) + (c1 * older) + (scale * qtbl[code >> 4]);
            older = newer;
            newer = x;
            *out++ = adx_q16_to_pcm(x);

            x = (c0 * newer) + (c1 * older) + (scale * qtbl[code & 15]);
            older = newer;
            newer = x;
            *out++ = adx_q16_to_pcm(x);
        }
    }
    delay[0] = adx_q16_to_pcm(newer);
    delay[1] = adx_q16_to_pcm(older);
    return nblk;
#else
    Uint8 *in;
    int blk;
    Sint16 scale;
    int i;
    register int code;
    register int sample;
    register Float c0;
    register Float c1;
    register Float newer;
    register Float older;
    register Float gain;
    register Float step;
    register Float x;

    in = (Uint8 *)ibuf;
    newer = (Float)(delay[0] << SAMPLE_SHIFT);
    older = (Float)(delay[1] << SAMPLE_SHIFT);
    c0 = (Float)(k0 << COEF_SHIFT) / SAMPLE_ONE;
    c1 = (Float)(k1 << COEF_SHIFT) / SAMPLE_ONE;

    for (blk = 0; blk < nblk; blk++) {
        scale = BIG_HALF(*(Sint16 *)in);
        if (scale & SCALE_END) {
            return blk;
        }
        gain = (Float)((scale & SCALE_MASK) + 1);
        in += 2;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            code = *in++;

            step = AdxQtblFloat0[code];
            x = (c0 * newer) + (c1 * older) + (gain * step);
            older = newer;
            newer = x;
            sample = (int)x;
            *obuf++ = sample >> SAMPLE_SHIFT;

            step = AdxQtblFloat1[code];
            x = (c0 * newer) + (c1 * older) + (gain * step);
            older = newer;
            newer = x;
            sample = (int)x;
            *obuf++ = sample >> SAMPLE_SHIFT;
        }
    }
    delay[0] = (int)newer >> SAMPLE_SHIFT;
    delay[1] = (int)older >> SAMPLE_SHIFT;
    return nblk;
#endif
}
