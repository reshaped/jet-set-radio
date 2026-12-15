/* ADX basic decoders' SPSD reader. every depth's data goes to the rings as
 * 16-bit words, and pcm_encoding keeps the depth for ADXB_GetOutBps */
#include "adx_bsc.h"
#include <string.h>

/* the header's format byte. the reader takes SPSD_4BIT and SPSD_4BIT_ALT
 * alike */
#define SPSD_16BIT 0
#define SPSD_8BIT 1
#define SPSD_4BIT 2
#define SPSD_4BIT_ALT 3
/* the shift that turns dtofs's 16-byte units into bytes */
#define SPSD_DTOFS_SHIFT 4

/* an SPSD header's first 44 bytes, read in place: its words are
 * little-endian */
typedef struct {
    char id[4];
    Uint8 rsv04[3];
    Uint8 dtofs; /* the data's offset, in 16-byte units */
    Uint8 format;
    Uint8 nch; /* the channels less 1 */
    Uint8 rsv0a[2];
    Sint32 dtlen;
    Uint8 rsv10[26];
    Uint16 sfreq;
} ADXB_SPSDHDR;

/* read the SPSD header at hdr. whatever the depth, *bps gets 16, and a block is
 * one word. *total gets the data's length in words. *pcmenc gets the depth's
 * ADXB_PCM value, or stays as it was for a format byte over SPSD_4BIT_ALT. it
 * returns 0, and checks nothing against size */
Sint32 ADX_DecodeInfoSpsd(ADXB_SPSDHDR *hdr, Sint32 size, Sint16 *dtofs,
                          Sint8 *enc, Sint8 *bps, Sint8 *blklen, Sint8 *nch,
                          Sint32 *sfreq, Sint32 *total, Sint32 *blksmpl,
                          Sint16 *pcmenc)
{
    ADXB_SPSDHDR *spsd = hdr;
    Sint32 *dtlen;
    Uint8 format;

    *dtofs = spsd->dtofs << SPSD_DTOFS_SHIFT;
#ifdef ADXB_SPSD_CHANNEL_MASK
    *nch = (spsd->nch & ADXB_SPSD_CHANNEL_MASK) + 1;
#else
    *nch = spsd->nch + 1;
#endif
    *sfreq = hdr->sfreq;
    format = hdr->format;
    switch (dtlen = &hdr->dtlen, format) {
    case SPSD_16BIT:
        *bps = 16;
        *blklen = *nch * 2;
        *blksmpl = 1;
        *total = *dtlen / 2;
        *pcmenc = ADXB_PCM16;
        break;
    case SPSD_8BIT:
        *bps = 8;
        *blklen = *nch;
        *blksmpl = 1;
        *total = *dtlen;
        *pcmenc = ADXB_PCM8;
        break;
    case SPSD_4BIT:
    case SPSD_4BIT_ALT:
        *bps = 4;
        *blklen = *nch;
        *blksmpl = 2;
        *total = *dtlen * 2;
        *pcmenc = ADXB_PCM4;
        break;
    }
    /* for any format, these overwrite every output the switch set but
     * *pcmenc */
    *blklen = 2;
    *blksmpl = 1;
    *total = *dtlen / 2;
    *bps = 16;
    *enc = -1;
    return 0;
}

Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Uint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err =
        ADX_DecodeInfoSpsd((ADXB_SPSDHDR *)hdr, size, &dtofs, &adxb->enc,
                           &adxb->bps, &adxb->blklen, &adxb->nch, &adxb->sfreq,
                           &adxb->total, &adxb->blksmpl, &adxb->pcm_encoding);
    if (err < 0) {
        return 0;
    }
    adxb->cof = 0;
    adxb->k1 = 0;
    adxb->k0 = 0;
    adxb->lp_type = 0;
    adxb->nloop = 0;
    adxb->lp_end_ofst = 0;
    adxb->lp_end_pos = 0;
    adxb->lp_start_ofst = 0;
    adxb->lp_start_pos = 0;
    adxb->lp_ins_nsmpl = 0;
    /* nch and blklen are counts, not characters */
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.nch = adxb->nch;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.blklen = adxb->blklen;
    adxb->dec.blksmpl = adxb->blksmpl;
    adxb->dec.obuf = adxb->pcmbuf;
    adxb->dec.obufsize = adxb->pcmbsize;
    adxb->dec.obufdist = adxb->pcmbdist;
    adxb->dec.coef[0] = adxb->k0;
    adxb->dec.coef[1] = adxb->k1;
    adxb->dec.dly = adxb->dly;
    adxb->wpos = 0;
    adxb->nsmpl = 0;
    adxb->format = ADXB_FORMAT_SPSD;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

void ADXB_ExecOneSpsd(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint16 *ibuf = (Sint16 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    if (adxb->stat == ADXB_STAT_PREP) {
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
            adxb->get_wr(adxb->get_obj, &dec->wpos, &dec->nroom, &dec->nleft);
            n = dec->obufsize - dec->wpos;
            if (n > dec->nroom) {
                n = dec->nroom;
            }
            if (n > dec->nblk) {
                n = dec->nblk;
            }
            obuf = dec->obuf;
            obufl = obuf + dec->wpos;
            if (adxb->nch == 2) {
                obufr = obuf + (dec->obufdist + dec->wpos);
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2];
                    obufr[i] = ibuf[(i * 2) + 1];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i];
                }
            }
            adxb->dec_nsmpl = n;
            adxb->dec_dtlen = n * adxb->nch * 2;
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);
        adxb->stat = ADXB_STAT_END;
    }
}

Sint32 ADXB_CheckSpsd(Uint8 *hdr)
{
    if (memcmp(hdr, "SPSD", 4) == 0) {
        return 1;
    }
    return 0;
}
