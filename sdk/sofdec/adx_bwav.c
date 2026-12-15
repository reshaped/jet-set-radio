/* ADX basic decoders' WAV reader, for 16-bit, 8-bit and 4-bit data. 4-bit
 * samples go to the rings packed, four to a 16-bit word */
#include "adx_bsc.h"
#include <string.h>

/* a fmt chunk's tag for PCM data */
#define WAV_TAG_PCM 1
/* a chunk's ID word and its size word, in bytes, which come before its body */
#define WAV_ID_LEN 4
#define WAV_CHUNK_HDR_LEN 8

#define ADX_LE32(p)                                                            \
    ((Uint32)(p)[0] | ((Uint32)(p)[1] << 8) | ((Uint32)(p)[2] << 16) |         \
     ((Uint32)(p)[3] << 24))

/* nothing reads adxb_wave_id: ADXB_CheckWav compares with a "WAVE" of its
 * own */
static char *adxb_fmt_id = "fmt ";
static char *adxb_wave_id = "WAVE";
static char *adxb_data_id = "data";

/* a fmt chunk's body, read in place: its fields are little-endian */
typedef struct {
    Uint16 tag;
    Sint16 nch;
    Sint32 sfreq;
    Sint32 byterate;
    Sint16 blkalign;
    Sint16 bps;
} ADXB_WAVFMT;

/* read the WAV header at hdr. hdr needs three readable bytes past size. the
 * search for the fmt and data IDs compares four bytes at every offset below
 * size. the first fmt ID must be at a multiple of 4. a block is one sample of
 * each channel. for 4-bit data it is one 16-bit word of each, four samples, and
 * *bps gets 16. *total gets the data's blocks. it returns 0, or -1 for a header
 * it refuses. it writes the outputs before it checks the depth, block size,
 * channels and rate. a depth other than 16, 8 or 4 leaves *pcmenc as it was */
Sint32 ADX_DecodeInfoWav(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                         Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                         Sint32 *total, Sint32 *blksmpl, Sint16 *pcmenc)
{
    ADXB_WAVFMT *fmt;
    Uint8 *p;
    Sint32 i;
    Uint32 dtlen;

    for (i = 0; i < size; i++) {
        if (memcmp(&hdr[i], adxb_fmt_id, WAV_ID_LEN) == 0) {
            break;
        }
    }
    if (i == size || i % 4 != 0) {
        return -1;
    }
    fmt = (ADXB_WAVFMT *)&hdr[i + WAV_CHUNK_HDR_LEN];
    if (fmt->tag > WAV_TAG_PCM) {
        return -1;
    }
    for (i = 0; i < size; i++) {
        if (memcmp(&hdr[i], adxb_data_id, WAV_ID_LEN) == 0) {
            break;
        }
    }
    if (i == size) {
        return -1;
    }
    p = (Uint8 *)&hdr[i + WAV_ID_LEN];
    dtlen = ADX_LE32(p);
    *dtofs = i + WAV_CHUNK_HDR_LEN;
    *enc = -1;
    p = (Uint8 *)&fmt->sfreq;
    *sfreq = ADX_LE32(p);
    *nch = fmt->nch;
    *bps = fmt->bps;
    *blklen = fmt->blkalign;
    /* @bug this divides by a block size of 0 before the check below refuses
     * it */
    *total = (Sint32)dtlen / *blklen;
    *blksmpl = 1;
    if (*bps == 16) {
        *pcmenc = ADXB_PCM16;
    } else if (*bps == 8) {
        *pcmenc = ADXB_PCM8;
    } else if (*bps == 4) {
        *blklen = *nch * 2;
        *blksmpl = 4;
        *total = dtlen / 2 / *nch;
        *bps = 16;
        *pcmenc = ADXB_PCM4;
    }
    if (*bps == 0) {
        return -1;
    }
    if (*blklen == 0) {
        return -1;
    }
    if (*nch <= 0 || *nch > 2) {
        return -1;
    }
    if (*sfreq == 0) {
        return -1;
    }
    return 0;
}

Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Uint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoWav((Sint8 *)hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                            &adxb->blklen, &adxb->nch, &adxb->sfreq,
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
    adxb->dec.nch = adxb->nch;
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
    adxb->format = ADXB_FORMAT_WAV;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

void ADXB_ExecOneWav16(ADXB adxb)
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

/* 8-bit WAV samples are unsigned, with silence at 128 */
void ADXB_ExecOneWav8(ADXB adxb)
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
                    obufl[i] = (ibuf[i * 2] - 128) << 8;
                    obufr[i] = (ibuf[(i * 2) + 1] - 128) << 8;
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = (ibuf[i] - 128) << 8;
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

/* two channels' bytes alternate in 4-bit data. each channel's word takes
 * every other byte, its low byte first */
void ADXB_ExecOneWav4(ADXB adxb)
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
                    obufl[i] = (ibuf[(i * 4) + 2] << 8) | ibuf[i * 4];
                    obufr[i] = (ibuf[(i * 4) + 3] << 8) | ibuf[(i * 4) + 1];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = (ibuf[(i * 2) + 1] << 8) | ibuf[i * 2];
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

Sint32 ADXB_CheckWav(Uint8 *hdr)
{
    if (memcmp(hdr, "RIFF", 4) == 0 && memcmp(hdr + 8, "WAVE", 4) == 0) {
        return 1;
    }
    return 0;
}

void ADXB_ExecOneWav(ADXB adxb)
{
    if (adxb->pcm_encoding == ADXB_PCM4) {
        ADXB_ExecOneWav4(adxb);
    } else if (adxb->pcm_encoding == ADXB_PCM8) {
        ADXB_ExecOneWav8(adxb);
    } else if (adxb->pcm_encoding == ADXB_PCM16) {
        ADXB_ExecOneWav16(adxb);
    }
}
