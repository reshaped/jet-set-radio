/* ADX basic decoders' AIFF reader. it needs a COMM chunk of AIFF_COMM_SIZE
 * bytes, before SSND. the chunk scan steps over COMM as that many bytes,
 * whatever its size. it steps over SSND only as far as its offset word. 8-bit
 * samples are signed, and samples of any other depth are read as 16-bit,
 * big-endian */
#include "adx_bsc.h"
#include <string.h>

/* "FORM", "AIFF", "COMM" and "SSND" as a little-endian read gives them */
#define AIFF_FORM 0x4d524f46UL
#define AIFF_AIFF 0x46464941UL
#define AIFF_COMM 0x4d4d4f43UL
#define AIFF_SSND 0x444e5353UL
/* a COMM chunk's bytes: the channels, the samples of each, a sample's bits and
 * an 80-bit rate */
#define AIFF_COMM_SIZE 18
/* the least size ADX_DecodeInfoAiff accepts, in bytes. it is also
 * ADXSJD_MAX_HDLEN, the most input adxsjd_decode_prep reads a header from. an
 * AIFF stream's header is read only once its first chunk holds that many */
#define AIFF_MIN_SIZE 0x1000
/* the exponent of a rate whose integer part is its mantissa's top 16 bits:
 * the 80-bit format's bias, 0x3fff, plus 15 */
#define AIFF_RATE_EXP 0x400e
/* a header's words are big-endian. each is read little-endian from its bytes,
 * at any address, and then swapped */
#define ADX_LE16(p) ((p)[0] | ((p)[1] << 8))
#define ADX_LE32(p)                                                            \
    ((Uint32)(p)[0] | ((Uint32)(p)[1] << 8) | ((Uint32)(p)[2] << 16) |         \
     ((Uint32)(p)[3] << 24))
#define ADX_SWAP16(v) ((((v) >> 8) & 0xff) | (((v) << 8) & 0xff00))
#define ADX_SWAP32(v)                                                          \
    ((((v) >> 24) & 0xff) | (((v) >> 8) & 0xff00) |                            \
     (((Uint32)(v) << 8) & 0xff0000) | ((Uint32)(v) << 24))

/* read the AIFF header at hdr. COMM gives *nch, *bps, and *nsmpl, the samples
 * of each channel. it also gives *sfreq, the integer part of a rate under
 * 65536. it returns the data's address, from SSND. it returns null for a file
 * that isn't FORM AIFF, or for a COMM chunk under AIFF_COMM_SIZE bytes */
Uint8 *adxb_ParseAiffHeader(Uint8 *hdr, Sint32 *sfreq, Sint32 *nch, Sint32 *bps,
                            Sint32 *nsmpl)
{
    Uint8 *p = hdr;
    Uint8 *end;
    Sint32 form;
    Uint8 *data;
    Sint32 fsize;
    Sint32 id;
    Sint32 csize;
    Uint32 ofst;
    Sint32 comm = 0;
    Sint32 ssnd = 0;
    Uint16 exp;
    Uint16 man;

#ifdef NONMATCHING
    data = NULL;
#endif
    form = ADX_LE32(p);
    p = p + 4;
    fsize = ADX_LE32(p);
    fsize = ADX_SWAP32(fsize);
    p += 4;
    id = ADX_LE32(p);
    p += 4;
    if (form != AIFF_FORM) {
        return NULL;
    }
    if (id != AIFF_AIFF) {
        return NULL;
    }
    end = p + fsize - 4;
    while (p < end) {
        id = ADX_LE32(p);
        p += 4;
        csize = ADX_LE32(p);
        csize = ADX_SWAP32(csize);
        p += 4;
        switch (id) {
        case AIFF_COMM:
            if (comm == 0) {
                if (csize < AIFF_COMM_SIZE) {
                    return NULL;
                }
                *nch = ADX_LE16(p);
                *nch = ADX_SWAP16(*nch);
                p += 2;
                *nsmpl = ADX_LE32(p);
                *nsmpl = ADX_SWAP32(*nsmpl);
                p += 4;
                *bps = ADX_LE16(p);
                *bps = ADX_SWAP16(*bps);
                p += 2;
                exp = ADX_LE16(p);
                exp = ADX_SWAP16(exp);
                p += 2;
                /* the top 16 of the mantissa's 64 bits */
                man = ADX_LE16(p);
                man = ADX_SWAP16(man);
                *sfreq = man >> (AIFF_RATE_EXP - exp);
                p += 8;
                comm = 1;
                if (comm && ssnd) {
                    return data;
                }
            }
            break;
        case AIFF_SSND:
            if (ssnd == 0) {
                Uint8 *snd = p;

                ofst = ADX_LE32(snd);
                ofst = ADX_SWAP32(ofst);
                snd += 4;
                /* @bug SSND's block size word lies between its offset word and
                 * its data. this counts ofst from the block size word, and so
                 * starts the data four bytes early */
                data = snd + ofst;
                p = snd;
                ssnd = 1;
                if (comm && ssnd) {
                    return data;
                }
            }
            break;
        default:
            p += (csize + 1) & ~1;
            break;
        }
    }
    /* @bug the scan can end without one of the chunks. without SSND,
     * adxb_ParseAiffHeader returns data uninitialized, or null in the port.
     * without COMM the outputs are never written */
    return data;
}

Sint32 ADXB_CheckAiff(Sint8 *hdr)
{
    if (memcmp(hdr, "FORM", 4) == 0 && memcmp(hdr + 8, "AIFF", 4) == 0) {
        return 1;
    }
    return 0;
}

/* read the AIFF header at hdr. *dtofs gets the data's offset, and the other
 * outputs get the format. a block is one sample of each channel. it returns 0,
 * or -1 with the format as it was. a size under AIFF_MIN_SIZE fails with *dtofs
 * 0. a header adxb_ParseAiffHeader refuses fails with *dtofs as it was. an
 * offset that isn't positive as a Sint16 fails with *dtofs set. size bounds
 * none of the reads */
Sint32 ADX_DecodeInfoAiff(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                          Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                          Sint32 *total, Sint32 *blksmpl)
{
    Sint32 rate;
    Sint32 nchan;
    Sint32 nbit;
    Sint32 nsmpl;
    Sint8 *data;

    if (size < AIFF_MIN_SIZE) {
        *dtofs = 0;
        return -1;
    }
    data = (Sint8 *)adxb_ParseAiffHeader((Uint8 *)hdr, &rate, &nchan, &nbit,
                                         &nsmpl);
    if (data == NULL) {
        return -1;
    }
    if ((*dtofs = data - hdr) <= 0) {
        return -1;
    }
    *sfreq = rate;
    *nch = nchan;
    *bps = nbit;
    *total = nsmpl;
    *enc = -1;
    *blklen = *nch * *bps / 8;
    *blksmpl = 1;
    return 0;
}

Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoAiff(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                             &adxb->blklen, &adxb->nch, &adxb->sfreq,
                             &adxb->total, &adxb->blksmpl);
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
    adxb->format = ADXB_FORMAT_AIFF;
    if (adxb->bps == 8) {
        adxb->pcm_encoding = ADXB_PCM8;
    } else {
        adxb->pcm_encoding = ADXB_PCM16;
    }
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

void ADXB_ExecOneAiff16(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint16 *ibuf = (Uint16 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;
    Uint16 smpl;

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
                    smpl = ibuf[i * 2];
                    obufl[i] = (smpl << 8) | (smpl >> 8);
                    smpl = ibuf[(i * 2) + 1];
                    obufr[i] = (smpl << 8) | (smpl >> 8);
                }
            } else {
                for (i = 0; i < n; i++) {
                    smpl = ibuf[i];
                    obufl[i] = (smpl << 8) | (smpl >> 8);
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

void ADXB_ExecOneAiff8(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint8 *ibuf = (Uint8 *)dec->ibuf;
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
                    obufl[i] = ibuf[i * 2] << 8;
                    obufr[i] = ibuf[(i * 2) + 1] << 8;
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i] << 8;
                }
            }
            adxb->dec_nsmpl = n;
            adxb->dec_dtlen = n * adxb->nch;
            adxb->stat = ADXB_STAT_EXEC;
        }
    }
    if (adxb->stat == ADXB_STAT_EXEC) {
        adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);
        adxb->stat = ADXB_STAT_END;
    }
}

void ADXB_ExecOneAiff(ADXB adxb)
{
    if (adxb->pcm_encoding == ADXB_PCM8) {
        ADXB_ExecOneAiff8(adxb);
    } else {
        ADXB_ExecOneAiff16(adxb);
    }
}
