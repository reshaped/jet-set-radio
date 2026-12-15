/* ADX basic decoders' state, for adx_bsc.c and the readers of the formats
 * other than ADX */
#ifndef ADX_BSC_H
#define ADX_BSC_H

#include <sg_xpt.h>
#include <sofdec.h>

/* a step's input and output. a step starts at ADXB_Start and ends with stat at
 * ADXB_STAT_END. it asks get_wr where to write, and adds the samples from ibuf
 * to the rings. it then tells add_wr the input bytes it took and the samples
 * it added to each ring. a step on any data but ADX's stops at nblk, at nroom
 * and at the ring's end */
typedef struct {
    /* ADXB_EntryData's input. for ADX data nblk counts the blocks of every
     * channel. for any other data it counts sets of bps bits from each
     * channel */
    Sint8 *ibuf;
    Sint32 nblk;
    /* the header's reader sets nch, blklen and blksmpl. it copies the
     * decoder's pcmbuf, pcmbsize and pcmbdist into obuf, obufsize and
     * obufdist */
    Sint32 nch;
    Sint32 blklen;
    Sint32 blksmpl;
    Sint16 *obuf;
    Sint32 obufsize;
    Sint32 obufdist;
    /* get_wr's results. only an ADX step reads nleft */
    Sint32 wpos;
    Sint32 nroom;
    Sint32 nleft;
    /* nothing reads coef or dly: the expander keeps the filter's coefficients
     * and each channel's delay */
    Sint16 coef[2];
    Sint16 *dly;
    Sint32 unk_34;
} ADXB_DEC;

typedef struct adxb_obj {
    Sint16 used;
    Sint16 unk_02;
    Sint32 stat;
    ADXPD xpd;
    Sint8 enc; /* an ADX header's encoding byte, or -1 for any other format */
    /* the input bits a step takes from each channel at a time. most formats
     * take one sample. SPSD and 4-bit WAV data take 16, a word that can hold
     * several samples. for ADX data bps is the header's sample bits, and a
     * step takes whole blocks */
    Sint8 bps;
    Sint8 nch;
    Sint8 blklen; /* bytes in a block */
    Sint32 blksmpl; /* samples of one channel in a block */
    Sint32 sfreq;
    Sint32 total;
    Sint16 cof; /* an ADX filter's cutoff in hertz, or 0 for any other format */
    Sint16 unk_1e;
    /* the loop, as ADX_DecodeInfoExLoop reads it. each other format's reader
     * sets these seven to 0 */
    Sint32 lp_ins_nsmpl;
    Sint16 nloop;
    Sint16 lp_type;
    Sint32 lp_start_pos;
    Sint32 lp_start_ofst;
    Sint32 lp_end_pos;
    Sint32 lp_end_ofst;
    Sint32 maxnch; /* ADXB_Create's maxnch. nothing reads it */
    /* each channel's ring of pcmbsize samples. the first is at pcmbuf, and the
     * second pcmbdist samples after it. an ADX step can run past a ring's end
     * by up to blksmpl - 1 samples. each ring needs that room after it.
     * ADXB_EndDecode copies those samples to the ring's start */
    Sint16 *pcmbuf;
    Sint32 pcmbsize;
    Sint32 pcmbdist;
    /* nothing gives k0, k1 or dly a value but 0 */
    Sint16 k0;
    Sint16 k1;
    Sint16 dly[ADXT_MAX_NCH];
    ADXB_DEC dec;
    ADXB_GETWR get_wr;
    void *get_obj;
    ADXB_ADDWR add_wr;
    void *add_obj;
    /* adxb_DefAddWr's counts, which adxb_DefGetWr reads: the samples added, and
     * the next step's offset in the rings. every header reader sets wpos to 0,
     * and each but the ADX reader sets nsmpl to 0 */
    Sint32 nsmpl;
    Sint32 wpos;
    /* the last step's results: the samples it added to each ring, and the
     * input bytes it took */
    Sint32 dec_nsmpl;
    Sint32 dec_dtlen;
    Sint16 format; /* an ADXB_FORMAT_ value, as sofdec.h defines them */
    /* an ADXB_PCM value, or adx_bau.c's ADXB_ULAW. an ADX header leaves it as
     * it was */
    Sint16 pcm_encoding;
} ADXB_OBJ;
/* pcm_encoding's values: a PCM sample's width */
#define ADXB_PCM16 0
#define ADXB_PCM8 1
#define ADXB_PCM4 2

#endif
