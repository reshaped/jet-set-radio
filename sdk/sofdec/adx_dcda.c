/* ADX stereo decoder, in floating point */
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

Sint32 ADX_DecodeSteFloat(Sint8 *ibuf, Sint32 nblk, Sint16 *obufl,
                          Sint16 *delayl, Sint16 *obufr, Sint16 *delayr,
                          Sint16 k0, Sint16 k1)
{
#ifdef NONMATCHING
    /* the original's (int)x is FTRC, which saturates past int's range,
     * where C leaves the conversion undefined. the port's adx_q16_to_pcm
     * saturates as FTRC does */
    const Uint8 *__restrict in = (const Uint8 *)ibuf;
    Sint16 *__restrict outl = obufl;
    Sint16 *__restrict outr = obufr;
    const float *__restrict qtbl = AdxQtblFloat;
    float newer_l = (float)delayl[0] * SAMPLE_ONE;
    float older_l = (float)delayl[1] * SAMPLE_ONE;
    float newer_r = (float)delayr[0] * SAMPLE_ONE;
    float older_r = (float)delayr[1] * SAMPLE_ONE;
    float c0 = (float)k0 * (1.0F / COEF_ONE);
    float c1 = (float)k1 * (1.0F / COEF_ONE);
    Sint32 pairs = nblk / 2;
    Sint32 blk;

    for (blk = 0; blk < pairs; blk++) {
        Uint32 header;
        float scale;
        Sint32 j;

        header = ((Uint32)in[0] << 8) | in[1];
        if (header & SCALE_END) {
            return blk * 2;
        }
        scale = (float)((header & SCALE_MASK) + 1);
        in += 2;
        for (j = 0; j < BLOCK_CODES; j += 2) {
            Uint32 code = *in++;
            float x;

            x = (c0 * newer_l) + (c1 * older_l) + (scale * qtbl[code >> 4]);
            older_l = newer_l;
            newer_l = x;
            *outl++ = adx_q16_to_pcm(x);

            x = (c0 * newer_l) + (c1 * older_l) + (scale * qtbl[code & 15]);
            older_l = newer_l;
            newer_l = x;
            *outl++ = adx_q16_to_pcm(x);
        }

        header = ((Uint32)in[0] << 8) | in[1];
        if (header & SCALE_END) {
            return blk * 2 + 1;
        }
        scale = (float)((header & SCALE_MASK) + 1);
        in += 2;
        for (j = 0; j < BLOCK_CODES; j += 2) {
            Uint32 code = *in++;
            float x;

            x = (c0 * newer_r) + (c1 * older_r) + (scale * qtbl[code >> 4]);
            older_r = newer_r;
            newer_r = x;
            *outr++ = adx_q16_to_pcm(x);

            x = (c0 * newer_r) + (c1 * older_r) + (scale * qtbl[code & 15]);
            older_r = newer_r;
            newer_r = x;
            *outr++ = adx_q16_to_pcm(x);
        }
    }
    delayl[0] = adx_q16_to_pcm(newer_l);
    delayl[1] = adx_q16_to_pcm(older_l);
    delayr[0] = adx_q16_to_pcm(newer_r);
    delayr[1] = adx_q16_to_pcm(older_r);
    return nblk;
#else
    int blk;
    int before_right;
    int before_left;
    Float step;
    Uint8 *in;
    Float x;
    Float newer_l;
    Float c1;
    Float gain;
    Float newer_r;
    Float older_l;
    int code;
    Float c0;
    int scale;
    int i;
    Float older_r;
    register int sample;

    in = (Uint8 *)ibuf;
    newer_l = (Float)(delayl[0] << SAMPLE_SHIFT);
    older_l = (Float)(delayl[1] << SAMPLE_SHIFT);
    newer_r = (Float)(delayr[0] << SAMPLE_SHIFT);
    older_r = (Float)(delayr[1] << SAMPLE_SHIFT);
    c0 = (Float)(k0 << COEF_SHIFT) / SAMPLE_ONE;
    c1 = (Float)(k1 << COEF_SHIFT) / SAMPLE_ONE;

    /* before_left and before_right count the blocks decoded before the pair's
     * left block and before its right. when a block ends the stream, the
     * decoder returns the blocks decoded before it */
    for (blk = 0, before_right = 1, before_left = 0; blk < nblk / 2;
         blk++, before_right = before_right + 2, before_left += 2) {
        scale = BIG_HALF(*(Sint16 *)in);
        if ((Sint16)scale & SCALE_END) {
            return before_left;
        }
        gain = (Float)(((Sint16)scale & SCALE_MASK) + 1);
        in += 2;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            code = *in++;

            step = AdxQtblFloat0[code];
            x = (c0 * newer_l) + (c1 * older_l) + (gain * step);
            older_l = newer_l;
            newer_l = x;
            sample = (int)x;
            *obufl++ = sample >> SAMPLE_SHIFT;

            step = AdxQtblFloat1[code];
            x = (c0 * newer_l) + (c1 * older_l) + (gain * step);
            older_l = newer_l;
            newer_l = x;
            sample = (int)x;
            *obufl++ = sample >> SAMPLE_SHIFT;
        }

        scale = BIG_HALF(*(Sint16 *)in);
        if ((Sint16)scale & SCALE_END) {
            return before_right;
        }
        gain = (Float)(((Sint16)scale & SCALE_MASK) + 1);
        in += 2;
        for (i = 0; i < BLOCK_CODES; i += 2) {
            code = *in++;

            step = AdxQtblFloat0[code];
            x = (c0 * newer_r) + (c1 * older_r) + (gain * step);
            older_r = newer_r;
            newer_r = x;
            sample = (int)x;
            *obufr++ = sample >> SAMPLE_SHIFT;

            step = AdxQtblFloat1[code];
            x = (c0 * newer_r) + (c1 * older_r) + (gain * step);
            older_r = newer_r;
            newer_r = x;
            sample = (int)x;
            *obufr++ = sample >> SAMPLE_SHIFT;
        }
    }
    delayl[0] = (int)newer_l >> SAMPLE_SHIFT;
    delayl[1] = (int)older_l >> SAMPLE_SHIFT;
    delayr[0] = (int)newer_r >> SAMPLE_SHIFT;
    delayr[1] = (int)older_r >> SAMPLE_SHIFT;

    return nblk;
#endif
}
