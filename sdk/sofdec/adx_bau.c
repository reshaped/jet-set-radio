/* ADX basic decoders' Sun AU reader: G.711 mu-law, or signed 8-bit or 16-bit
 * linear PCM. the header's words and 16-bit samples are big-endian */
#include "adx_bsc.h"
#include <string.h>

/* pcm_encoding's value for mu-law, the same as ADXB_PCM4. AU data never holds
 * 4-bit PCM */
#define ADXB_ULAW 2
/* ".snd", and ".sd" with a NUL, as a little-endian read gives them */
#define AU_MAGIC 0x646e732eUL
#define AU_MAGIC_SD 0x0064732eUL
/* the header's encodings, by Sun's numbers */
#define AU_ULAW 1
#define AU_LINEAR8 2
#define AU_LINEAR16 3
/* the least size ADX_DecodeInfoAu accepts, in bytes: the magic and the data's
 * offset. the reader reads the four words after them whatever the size */
#define AU_MIN_SIZE 8
/* a header's words are big-endian. each is read little-endian from its bytes,
 * at any address, and then swapped */
#define ADX_LE32(p)                                                            \
    ((Uint32)(p)[0] | ((Uint32)(p)[1] << 8) | ((Uint32)(p)[2] << 16) |         \
     ((Uint32)(p)[3] << 24))
#define ADX_SWAP32(v)                                                          \
    ((((v) >> 24) & 0xff) | (((v) >> 8) & 0xff00) |                            \
     (((Uint32)(v) << 8) & 0xff0000) | ((Uint32)(v) << 24))

/* each mu-law code's 16-bit linear sample */
static Sint16 ulaw_table[256] = {
    -32124, -31100, -30076, -29052, -28028, -27004, -25980, -24956, -23932,
    -22908, -21884, -20860, -19836, -18812, -17788, -16764, -15996, -15484,
    -14972, -14460, -13948, -13436, -12924, -12412, -11900, -11388, -10876,
    -10364, -9852,  -9340,  -8828,  -8316,  -7932,  -7676,  -7420,  -7164,
    -6908,  -6652,  -6396,  -6140,  -5884,  -5628,  -5372,  -5116,  -4860,
    -4604,  -4348,  -4092,  -3900,  -3772,  -3644,  -3516,  -3388,  -3260,
    -3132,  -3004,  -2876,  -2748,  -2620,  -2492,  -2364,  -2236,  -2108,
    -1980,  -1884,  -1820,  -1756,  -1692,  -1628,  -1564,  -1500,  -1436,
    -1372,  -1308,  -1244,  -1180,  -1116,  -1052,  -988,   -924,   -876,
    -844,   -812,   -780,   -748,   -716,   -684,   -652,   -620,   -588,
    -556,   -524,   -492,   -460,   -428,   -396,   -372,   -356,   -340,
    -324,   -308,   -292,   -276,   -260,   -244,   -228,   -212,   -196,
    -180,   -164,   -148,   -132,   -120,   -112,   -104,   -96,    -88,
    -80,    -72,    -64,    -56,    -48,    -40,    -32,    -24,    -16,
    -8,     0,      32124,  31100,  30076,  29052,  28028,  27004,  25980,
    24956,  23932,  22908,  21884,  20860,  19836,  18812,  17788,  16764,
    15996,  15484,  14972,  14460,  13948,  13436,  12924,  12412,  11900,
    11388,  10876,  10364,  9852,   9340,   8828,   8316,   7932,   7676,
    7420,   7164,   6908,   6652,   6396,   6140,   5884,   5628,   5372,
    5116,   4860,   4604,   4348,   4092,   3900,   3772,   3644,   3516,
    3388,   3260,   3132,   3004,   2876,   2748,   2620,   2492,   2364,
    2236,   2108,   1980,   1884,   1820,   1756,   1692,   1628,   1564,
    1500,   1436,   1372,   1308,   1244,   1180,   1116,   1052,   988,
    924,    876,    844,    812,    780,    748,    716,    684,    652,
    620,    588,    556,    524,    492,    460,    428,    396,    372,
    356,    340,    324,    308,    292,    276,    260,    244,    228,
    212,    196,    180,    164,    148,    132,    120,    112,    104,
    96,     88,     80,     72,     64,     56,     48,     40,     32,
    24,     16,     8,      0,
};

/* read the AU header at hdr. the header gives *sfreq the rate, *nch the
 * channels, *bps a sample's bits and *total each channel's samples. *pcmenc
 * gets the encoding, as pcm_encoding holds it. it returns the data's address.
 * it returns null for another magic, a data offset past size, or an encoding
 * outside the three */
Uint8 *adxb_ParseAuHeader(Uint8 *hdr, Sint32 size, Sint32 *sfreq, Sint32 *nch,
                          Sint32 *bps, Sint32 *total, Sint32 *pcmenc)
{
    Uint8 *p = hdr;
    Uint32 magic;
    Uint32 word;
    Sint32 ofst;
    Uint32 dtlen;
    Uint32 fmt;

    magic = ADX_LE32(p);
    p += 4;
    if (magic != AU_MAGIC_SD && magic != AU_MAGIC) {
        return NULL;
    }
    word = ADX_LE32(p);
    p += 4;
    ofst = ADX_SWAP32(word);
#ifdef ADXB_UNSIGNED_AU_OFFSET
    if ((Uint32)ofst > (Uint32)size) {
#else
    if (ofst > size) {
#endif
        return NULL;
    }
    word = ADX_LE32(p);
    dtlen = ADX_SWAP32(word);
    p += 4;
    word = ADX_LE32(p);
    fmt = ADX_SWAP32(word);
    p += 4;
    switch (fmt) {
    case AU_ULAW:
        *pcmenc = ADXB_ULAW;
        *bps = 8;
        break;
    case AU_LINEAR8:
        *pcmenc = ADXB_PCM8;
        *bps = 8;
        break;
    case AU_LINEAR16:
        *pcmenc = ADXB_PCM16;
        *bps = 16;
        break;
    default:
        return NULL;
    }
    *sfreq = ADX_LE32(p);
    *sfreq = ADX_SWAP32(*sfreq);
    p += 4;
    *nch = ADX_LE32(p);
    *nch = ADX_SWAP32(*nch);
    if (*pcmenc == ADXB_ULAW) {
        *total = dtlen / *nch;
    } else if (*pcmenc == ADXB_PCM8) {
        *total = dtlen / *nch;
    } else if (*pcmenc == ADXB_PCM16) {
        *total = (dtlen >> 1) / *nch;
    } else {
        /* not reached: the switch leaves *pcmenc one of the three */
        *total = 0x7fff0000;
    }
    return (Uint8 *)((Uint32)hdr + ofst);
}

Sint32 ADXB_CheckAu(Sint8 *hdr)
{
    if (memcmp(hdr, ".snd", 4) == 0 || memcmp(hdr, ".sd", 4) == 0) {
        return 1;
    }
    return 0;
}

/* read the AU header at hdr. *dtofs gets the data's offset, *pcmenc the
 * encoding, and the other outputs the format. a block is one sample of each
 * channel. it returns 0, or -1 with the format as it was. a size under
 * AU_MIN_SIZE fails with *dtofs 0. a header adxb_ParseAuHeader refuses fails
 * with *dtofs and *pcmenc as they were. an offset that isn't positive as a
 * Sint16 fails with both set */
Sint32 ADX_DecodeInfoAu(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                        Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                        Sint32 *total, Sint32 *blksmpl, Sint32 *pcmenc)
{
    Sint32 rate;
    Sint32 nchan;
    Sint32 nbit;
    Sint32 nsmpl;
    Sint8 *data;
    Sint16 ofst;

    if (size < AU_MIN_SIZE) {
        *dtofs = 0;
        return -1;
    }
    data = (Sint8 *)adxb_ParseAuHeader((Uint8 *)hdr, size, &rate, &nchan, &nbit,
                                       &nsmpl, pcmenc);
    if (data == NULL) {
        return -1;
    } else {
        ofst = data - hdr;
        *dtofs = ofst;
        if (ofst <= 0) {
            return -1;
        }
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

Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 pcmenc;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoAu(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                           &adxb->blklen, &adxb->nch, &adxb->sfreq,
                           &adxb->total, &adxb->blksmpl, &pcmenc);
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
    adxb->format = ADXB_FORMAT_AU;
    adxb->pcm_encoding = pcmenc;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

void ADXB_ExecOneAu16(ADXB adxb)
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

void ADXB_ExecOneAu8(ADXB adxb)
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

void ADXB_ExecOneAuUlaw(ADXB adxb)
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
                    obufl[i] = ulaw_table[ibuf[i * 2]];
                    obufr[i] = ulaw_table[ibuf[(i * 2) + 1]];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ulaw_table[ibuf[i]];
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

void ADXB_ExecOneAu(ADXB adxb)
{
    if (adxb->pcm_encoding == ADXB_ULAW) {
        ADXB_ExecOneAuUlaw(adxb);
    } else if (adxb->pcm_encoding == ADXB_PCM8) {
        ADXB_ExecOneAu8(adxb);
    } else {
        ADXB_ExecOneAu16(adxb);
    }
}
