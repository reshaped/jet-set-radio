/* ADX basic decoders. a decoder reads a stream's header. it then puts the
 * stream's samples in a ring for each channel, a step at a time. ADX data goes
 * through an expander. adx_bsps.c, adx_bwav.c, adx_baif.c and adx_bau.c read
 * the other formats */
#include "adx_bsc.h"
#include <string.h>

#define ADXB_MAX_OBJ 8
#define ADX_SWAP16(x) ((((x) >> 8) & 0xff) | (((x) << 8) & 0xff00))

ADXB_OBJ adxb_obj[ADXB_MAX_OBJ];

Sint32 ADXB_CheckSpsd(Uint8 *hdr);
Sint32 ADXB_CheckWav(Uint8 *hdr);
Sint32 ADXB_CheckAiff(Sint8 *hdr);
Sint32 ADXB_CheckAu(Sint8 *hdr);
Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Uint8 *hdr, Sint32 size);
Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Uint8 *hdr, Sint32 size);
Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Sint8 *hdr, Sint32 size);
Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Sint8 *hdr, Sint32 size);
void ADXB_ExecOneSpsd(ADXB adxb);
void ADXB_ExecOneWav(ADXB adxb);
void ADXB_ExecOneAiff(ADXB adxb);
void ADXB_ExecOneAu(ADXB adxb);

void ADXB_Init(void)
{
    ADXPD_Init();
    memset(adxb_obj, 0, sizeof(adxb_obj));
}

/* a new decoder's get_wr, which ADXSJD_Create replaces at once. the room runs
 * from wpos to the ring's end, and *nleft is total less nsmpl */
/* @bug an ADX header resets wpos but not nsmpl. after a second ADX header,
 * *nleft falls short of the new stream's total */
Sint16 *adxb_DefGetWr(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *nleft)
{
    ADXB adxb = obj;

    *wpos = adxb->wpos;
    *nroom = adxb->pcmbsize - adxb->wpos;
    *nleft = adxb->total - adxb->nsmpl;
    return adxb->pcmbuf;
}

void adxb_DefAddWr(void *obj, Sint32 wsize, Sint32 wnsmpl)
{
    ADXB adxb = obj;

    adxb->wpos += wnsmpl;
    adxb->nsmpl += wnsmpl;
}

ADXB ADXB_Create(Sint32 maxnch, Sint16 *pcmbuf, Sint32 pcmbsize,
                 Sint32 pcmbdist)
{
    ADXB adxb;
    Sint32 i;

    for (i = 0; i < ADXB_MAX_OBJ; i++) {
        if (adxb_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXB_MAX_OBJ) {
        return NULL;
    }
    adxb = &adxb_obj[i];
    memset(adxb, 0, sizeof(ADXB_OBJ));
    adxb->used = 1;
    adxb->xpd = ADXPD_Create();
    if (adxb->xpd == NULL) {
        ADXB_Destroy(adxb);
        return NULL;
    }
    adxb->maxnch = maxnch;
    adxb->pcmbuf = pcmbuf;
    adxb->pcmbsize = pcmbsize;
    adxb->pcmbdist = pcmbdist;
    adxb->get_wr = adxb_DefGetWr;
    adxb->get_obj = adxb;
    adxb->add_wr = adxb_DefAddWr;
    adxb->add_obj = adxb;
    return adxb;
}

void ADXB_Destroy(ADXB adxb)
{
    if (adxb != NULL) {
        ADXPD_Destroy(adxb->xpd);
        memset(adxb, 0, sizeof(ADXB_OBJ));
        adxb->used = 0;
    }
}

Sint32 ADXB_DecodeHeaderAdx(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err =
        ADX_DecodeInfo(hdr, size, &dtofs, &adxb->enc, &adxb->bps, &adxb->blklen,
                       &adxb->nch, &adxb->sfreq, &adxb->total, &adxb->blksmpl);
    if (err < 0) {
        return 0;
    }
    err = ADX_DecodeInfoExADPCM2(hdr, size, &adxb->cof);
    if (err < 0) {
        return 0;
    }
    ADXPD_SetCoef(adxb->xpd, adxb->sfreq, adxb->cof);
    /* @bug nothing checks what ADX_DecodeInfoExLoop returns. a header whose
     * loop count isn't 0 or 1 leaves that count in nloop. lp_type and the
     * loop's positions and offsets keep what an earlier header or ADXB_Create
     * left. adxt_stat_decinfo takes any count above 0 as a loop */
    ADX_DecodeInfoExLoop(hdr, size, &adxb->lp_ins_nsmpl, &adxb->nloop,
                         &adxb->lp_type, &adxb->lp_start_pos,
                         &adxb->lp_start_ofst, &adxb->lp_end_pos,
                         &adxb->lp_end_ofst);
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
    adxb->format = ADXB_FORMAT_ADX;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

Sint32 ADXB_DecodeHeader(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Uint16 mark;

    mark = ADX_SWAP16(*(Uint16 *)hdr);
    if (mark == ADX_MARK) {
        return ADXB_DecodeHeaderAdx(adxb, hdr, size);
    } else if (ADXB_CheckSpsd((Uint8 *)hdr)) {
        return ADXB_DecodeHeaderSpsd(adxb, (Uint8 *)hdr, size);
    } else if (ADXB_CheckWav((Uint8 *)hdr)) {
        return ADXB_DecodeHeaderWav(adxb, (Uint8 *)hdr, size);
    } else if (ADXB_CheckAiff(hdr)) {
        return ADXB_DecodeHeaderAiff(adxb, hdr, size);
    } else if (ADXB_CheckAu(hdr)) {
        return ADXB_DecodeHeaderAu(adxb, hdr, size);
    }
    return 0;
}

void ADXB_EntryGetWrFunc(ADXB adxb, ADXB_GETWR func, void *obj)
{
    adxb->get_wr = func;
    adxb->get_obj = obj;
}

void ADXB_EntryAddWrFunc(ADXB adxb, ADXB_ADDWR func, void *obj)
{
    adxb->add_wr = func;
    adxb->add_obj = obj;
}

Sint16 *ADXB_GetPcmBuf(ADXB adxb)
{
    return adxb->pcmbuf;
}

Sint32 ADXB_GetFormat(ADXB adxb)
{
    return adxb->format;
}

Sint32 ADXB_GetSfreq(ADXB adxb)
{
    return adxb->sfreq;
}

Sint32 ADXB_GetNumChan(ADXB adxb)
{
    return adxb->nch;
}

#ifdef ADXB_HAS_GET_BPS
Sint32 ADXB_GetBps(ADXB adxb)
{
    return adxb->bps;
}
#endif

/* the bits of each sample in the rings' 16-bit words. 4-bit and 8-bit SPSD
 * data stays packed there at its own bits, and 4-bit WAV data at 4. any other
 * data has 16 */
Sint32 ADXB_GetOutBps(ADXB adxb)
{
    if (adxb->format == ADXB_FORMAT_ADX) {
        return 16;
    }
    if (adxb->format == ADXB_FORMAT_SPSD) {
        if (adxb->pcm_encoding == ADXB_PCM4) {
            return 4;
        } else if (adxb->pcm_encoding == ADXB_PCM8) {
            return 8;
        }
    } else if (adxb->format == ADXB_FORMAT_WAV &&
               adxb->pcm_encoding == ADXB_PCM4) {
        return 4;
    }
    return 16;
}

Sint32 ADXB_GetBlkSmpl(ADXB adxb)
{
    return adxb->blksmpl;
}

Sint32 ADXB_GetBlkLen(ADXB adxb)
{
    return adxb->blklen;
}

Sint32 ADXB_GetTotalNumSmpl(ADXB adxb)
{
    return adxb->total;
}

Sint32 ADXB_GetCof(ADXB adxb)
{
    return adxb->cof;
}

Sint32 ADXB_GetLpInsNsmpl(ADXB adxb)
{
    return adxb->lp_ins_nsmpl;
}

Sint32 ADXB_GetNumLoop(ADXB adxb)
{
    return adxb->nloop;
}

Sint32 ADXB_GetLpStartPos(ADXB adxb)
{
    return adxb->lp_start_pos;
}

Sint32 ADXB_GetLpStartOfst(ADXB adxb)
{
    return adxb->lp_start_ofst;
}

Sint32 ADXB_GetLpEndPos(ADXB adxb)
{
    return adxb->lp_end_pos;
}

Sint32 ADXB_GetLpEndOfst(ADXB adxb)
{
    return adxb->lp_end_ofst;
}

Sint32 ADXB_GetStat(ADXB adxb)
{
    return adxb->stat;
}

void ADXB_EntryData(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen)
{
    if (adxb->format == ADXB_FORMAT_ADX) {
        adxb->dec.ibuf = ibuf;
        adxb->dec.nblk = ibuflen / adxb->blklen;
    } else {
        adxb->dec.ibuf = ibuf;
        adxb->dec.nblk = ibuflen / ((adxb->bps / 8) * adxb->nch);
    }
    adxb->dec.unk_34 = 0;
    adxb->dec_nsmpl = 0;
    adxb->dec_dtlen = 0;
}

void ADXB_Start(ADXB adxb)
{
    if (adxb->stat == ADXB_STAT_STOP) {
        adxb->stat = ADXB_STAT_PREP;
    }
}

void ADXB_Stop(ADXB adxb)
{
    ADXPD_Stop(adxb->xpd);
    adxb->stat = ADXB_STAT_STOP;
}

void ADXB_Reset(ADXB adxb)
{
    if (adxb->stat == ADXB_STAT_END) {
        ADXPD_Reset(adxb->xpd);
        adxb->wpos = 0;
        adxb->stat = ADXB_STAT_STOP;
    }
}

Sint32 ADXB_GetDecDtLen(ADXB adxb)
{
    return adxb->dec_dtlen;
}

Sint32 ADXB_GetDecNumSmpl(ADXB adxb)
{
    return adxb->dec_nsmpl;
}

ADXPD ADXB_GetAdxpd(ADXB adxb)
{
    return adxb->xpd;
}

/* start the expander on nblk blocks at dec.ibuf, which it decodes into the
 * ring from dec.wpos */
void ADXB_EvokeExpandMono(ADXB adxb, Sint32 nblk)
{
    ADXB_DEC *dec = &adxb->dec;
    ADXPD xpd = adxb->xpd;
    Sint8 *ibuf = adxb->dec.ibuf;
    Sint16 *obuf = dec->obuf;

    obuf += dec->wpos;
    ADXPD_EntryMono(xpd, ibuf, nblk, obuf);
    ADXPD_Start(xpd);
}

/* as ADXB_EvokeExpandMono for two channels: nblk blocks of each, which
 * alternate in dec.ibuf, into the two rings */
void ADXB_EvokeExpandSte(ADXB adxb, Sint32 nblk)
{
    ADXB_DEC *dec = &adxb->dec;
    ADXPD xpd = adxb->xpd;
    Sint8 *ibuf = adxb->dec.ibuf;
    Sint16 *obufl = dec->obuf;
    Sint16 *obufr;

    obufl += dec->wpos;
    obufr = obufl + dec->obufdist;
    ADXPD_EntrySte(xpd, ibuf, nblk * 2, obufl, obufr);
    ADXPD_Start(xpd);
}

/* start the expander on the most blocks that the input, the room, the ring's
 * end and nleft allow. each cap counts one channel's blocks. the ring's end and
 * nleft count a part block as whole, so the last block may pass either.
 * ADXB_EndDecode copies the samples past the ring's end to its start. it leaves
 * pad, the samples past nleft, out of its count. where nleft is under the
 * room, the room grows by pad, so that nleft's last block fits */
void ADXB_EvokeDecode(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint32 nblk;
    Sint32 nfree;
    Sint32 end;
    Sint32 pad;
    Sint32 wpos;
    Sint32 nroom;
    Sint32 nleft;
    Sint32 blksmpl;
    Sint32 nblk_left;
    Sint32 nblk_room;

    nblk = dec->nblk / dec->nch;
    nfree = dec->obufsize;
    wpos = dec->wpos;
    nroom = dec->nroom;
    blksmpl = dec->blksmpl;
    nleft = dec->nleft;
    nblk_left = (nleft + blksmpl - 1) / blksmpl;
    pad = blksmpl - ((nleft + blksmpl - 1) % blksmpl) - 1;
    nfree -= wpos;
    nfree = (nfree + blksmpl - 1) / blksmpl;
    end = nfree * blksmpl;
    /* nfree never caps nblk where this raises it: nblk_left caps nblk lower */
    if (nblk_left < nfree) {
        if (end - pad + wpos < dec->obufsize) {
            nfree++;
        }
    }
    if (nleft < nroom) {
        nroom += pad;
    }
    nblk_room = nroom / blksmpl;
    if (nblk > nblk_room) {
        nblk = nblk_room;
    }
    if (nblk > nblk_left) {
        nblk = nblk_left;
    }
    if (nblk > nfree) {
        nblk = nfree;
    }
    if (dec->nch == 2) {
        ADXB_EvokeExpandSte(adxb, nblk);
    } else {
        ADXB_EvokeExpandMono(adxb, nblk);
    }
}

void memcpy2(Sint16 *dst, Sint16 *src, Sint32 nword)
{
    for (; nword > 0; nword--) {
        *dst++ = *src++;
    }
}

/* copy nword samples per channel from past each ring's end back to its
 * start. each ring holds size samples. the second starts dist samples after
 * the first */
void ADXB_CopyExtraBufSte(Sint16 *obuf, Sint32 size, Sint32 dist, Sint32 nword)
{
    memcpy2(obuf, obuf + size, nword);
    memcpy2(obuf + dist, obuf + (size + dist), nword);
}

void ADXB_CopyExtraBufMono(Sint16 *obuf, Sint32 size, Sint32 dist, Sint32 nword)
{
    memcpy2(obuf, obuf + size, nword);
}

/* count the step the expander has finished. dec_dtlen gets the bytes of the
 * blocks it decoded, and dec_nsmpl their samples of one channel. a step that
 * reaches nleft leaves the pad samples past it out of dec_nsmpl. the counted
 * samples past a ring's end are copied to its start */
void ADXB_EndDecode(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint32 blksmpl = dec->blksmpl;
    Sint32 blklen = dec->blklen;
    Sint32 nleft = dec->nleft;
    Sint32 wpos = dec->wpos;
    Sint16 *obuf = dec->obuf;
    Sint32 pcmbsize = adxb->pcmbsize;
    Sint32 pcmbdist = adxb->pcmbdist;
    Sint32 nblk_left = (nleft + blksmpl - 1) / blksmpl;
    Sint32 pad = blksmpl - ((nleft + blksmpl - 1) % blksmpl) - 1;
    Sint32 nblk = ADXPD_GetNumBlk(adxb->xpd);
    Sint32 nsmpl = blksmpl * nblk / dec->nch;

    /* @bug nblk_left counts one channel's blocks, and nblk both channels'. a
     * stereo step of half nblk_left's blocks per channel or more, but not all,
     * takes pad off nsmpl though no block passes nleft. the next step then
     * writes over the last pad samples this one decoded */
    if (nblk_left <= nblk) {
        nsmpl -= pad;
    }
    wpos = wpos + nsmpl;
    adxb->dec_nsmpl = nsmpl;
    adxb->dec_dtlen = blklen * nblk;
    if (wpos >= pcmbsize) {
        wpos -= pcmbsize;
        if (dec->nch == 2) {
            ADXB_CopyExtraBufSte(obuf, pcmbsize, pcmbdist, wpos);
        } else {
            ADXB_CopyExtraBufMono(obuf, pcmbsize, pcmbdist, wpos);
        }
    }
}

void ADXB_ExecOneAdx(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;

    if (adxb->stat == ADXB_STAT_PREP) {
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
            adxb->get_wr(adxb->get_obj, &dec->wpos, &dec->nroom, &dec->nleft);
            ADXB_EvokeDecode(adxb);
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        ADXPD_ExecHndl(adxb->xpd);
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_END) {
            ADXB_EndDecode(adxb);
            ADXPD_Reset(adxb->xpd);
            adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);
            adxb->stat = ADXB_STAT_END;
        }
    }
}

void ADXB_ExecHndl(ADXB adxb)
{
    if (adxb->format == ADXB_FORMAT_ADX) {
        ADXB_ExecOneAdx(adxb);
    } else if (adxb->format == ADXB_FORMAT_SPSD) {
        ADXB_ExecOneSpsd(adxb);
    } else if (adxb->format == ADXB_FORMAT_AIFF) {
        ADXB_ExecOneAiff(adxb);
    } else if (adxb->format == ADXB_FORMAT_AU) {
        ADXB_ExecOneAu(adxb);
    } else if (adxb->format == ADXB_FORMAT_WAV) {
        ADXB_ExecOneWav(adxb);
    }
}

void ADXB_ExecServer(void)
{
    Sint32 i;
    ADXB adxb;

    for (i = 0; i < ADXB_MAX_OBJ; i++) {
        adxb = &adxb_obj[i];
        if (adxb->used == 1) {
            ADXB_ExecHndl(adxb);
        }
    }
}
