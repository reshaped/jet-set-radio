/* the middleware's sound buffers, mwSb 1.33 */
#include <mw_rna.h>
#include <mw_sdbuf.h>
#include <mw_sdsb.h>
#include <sd_mw.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>
#include <string.h>

const char *volatile mwg_sb_build =
    "\nmwSb Ver.1.33 Build:Mar 06 2000 20:10:20\n";
struct mw_sblib_vtbl mwg_sblib_vtbl = {
    {NULL, NULL, NULL},
    mwSbInit,
    mwSbFinish,
    mwSbOpenPort,
};
struct mw_sb_vtbl mwg_sb_vtbl = {
    {NULL, NULL, NULL}, mwSbClosePort,     mwSbPlay,          mwSbStop,
    mwSbGetBufSize,     mwSbSetNumChan,    mwSbGetPlayPos,    mwSbSetSfreq,
    mwSbGetSfreq,       mwSbSetBitPerSmpl, mwSbGetBitPerSmpl, mwSbSetVol,
    mwSbGetVol,         mwSbSetPan,        mwSbGetPan,        mwSbSetExPrm,
    mwSbGetExPrm,       mwSbTrns,          mwSbGetTrnsStat,   mwSbAdjstBufPause,
    mwSbAdjstBufDscrd,
};
struct mw_sb mwg_sb_obj[MW_SB_NUM];
Uint8 mwg_sb_pbuf[2 * MW_SB_BLOCK_SIZE];
Uint32 mwg_sb_tcnt[3];

void mwSbInit(void *arg)
{
    (void)arg;
    (void)mwg_sb_build;
    memset(mwg_sb_obj, 0, sizeof(mwg_sb_obj));
    mwSndBufInit();
}

void mwSbFinish(void)
{
    memset(mwg_sb_obj, 0, sizeof(mwg_sb_obj));
}

struct mw_sb *mwlSbAlloc(void)
{
    Sint32 i;
    struct mw_sb *found = NULL;

    for (i = 0; i < MW_SB_NUM; i++) {
        if (!mwg_sb_obj[i].used) {
            found = &mwg_sb_obj[i];
            break;
        }
    }
    return found;
}

struct mw_sb *mwSbOpenPort(Sint32 nch)
{
    struct mw_sb *sb;
    Sint32 i;
    Sint32 j;
    Sint32 bank[MW_SB_CHAN_MAX];
    Sint32 adr;
    SDMEMBLK blk;
    SDPSTM port;
    SDE_ERR result;

    if (nch < 1 || nch > MW_SB_CHAN_MAX) {
        mwRnaErrCallFunc("E1221:Illigal parameter(NCH) in mwSndOpenPort");
        return NULL;
    }
    sb = mwlSbAlloc();
    if (sb == NULL) {
        mwRnaErrCallFunc("E1222:Not enough instance(MWSND) in mwSndOpenPort");
        return NULL;
    }
    sb->vtbl = &mwg_sb_vtbl;
    for (i = 0; i < nch; i++) {
        sb->buf[i] = mwSndBufCreate();
        if (sb->buf[i] == NULL) {
            mwRnaErrCallFunc("E1223:Cannot create MWSBUF in mwSndOpenPort");
            for (j = 0; j < i; j++) {
                mwSndBufDestroy(sb->buf[j]);
            }
            return NULL;
        }
        bank[i] = mwSndBufGetNo(sb->buf[i]);
    }
    for (i = 0; i < nch; i++) {
        adr = SD_SND_MEM_SIZE - ((SD_BANK_MAX - bank[i]) * MW_SB_RING_PITCH);
        result = sdSndMemAllocateBank(SDE_DATA_TYPE_PSTM_RING_BUF, bank[i], adr,
                                      MW_SB_RING_SIZE);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1224:sdSndMemAllocateBank return error in mwSndOpenPort");
        }
        sb->ring_adr[i] = adr;
    }
    sb->ring_size = MW_SB_RING_SIZE;
    for (i = 0; i < nch; i++) {
        result = sdMemBlkCreate(&blk);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1225:sdMemBlkCreate return error in mwSndOpenPort");
            for (j = 0; j < i; j++) {
                result = sdMemBlkDestroy(sb->trns_blk[j]);
                if (result != SDE_ERR_NOTHING) {
                    mwRnaErrCallFunc(
                        "E1229:sdMemBlkDestroy return error in mwSndOpenPort");
                }
            }
            for (j = 0; j < nch; j++) {
                mwSndBufDestroy(sb->buf[j]);
            }
            return NULL;
        }
        sb->trns_blk[i] = blk;
    }
    for (i = 0; i < nch; i++) {
        result = sdMemBlkCreate(&blk);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1225:sdMemBlkCreate return error in mwSndOpenPort");
            /* @bug neither loop below keeps sdMemBlkDestroy's result. result
             * still holds sdMemBlkCreate's error, so each block given back
             * reports E1229. the GCC port tests each destroy's own result */
            for (j = 0; j < i; j++) {
#ifdef NONMATCHING
                result = sdMemBlkDestroy(sb->ex_blk[j]);
#else
                sdMemBlkDestroy(sb->ex_blk[j]);
#endif
                if (result != SDE_ERR_NOTHING) {
                    mwRnaErrCallFunc(
                        "E1229:sdMemBlkDestroy return error in mwSndOpenPort");
                }
            }
            for (j = 0; j < nch; j++) {
#ifdef NONMATCHING
                result = sdMemBlkDestroy(sb->trns_blk[j]);
#else
                sdMemBlkDestroy(sb->trns_blk[j]);
#endif
                if (result != SDE_ERR_NOTHING) {
                    mwRnaErrCallFunc(
                        "E1229:sdMemBlkDestroy return error in mwSndOpenPort");
                }
            }
            for (j = 0; j < nch; j++) {
                mwSndBufDestroy(sb->buf[j]);
            }
            return NULL;
        }
        sb->ex_blk[i] = blk;
    }
    if (nch == 1) {
        result = sdPstmOpenPortMw(&port, nch, (Sint8)bank[0]);
    } else {
        result = sdPstmOpenPortMw(&port, nch, (Sint8)bank[0], (Sint8)bank[1]);
    }
    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1226:sdPstmOpenPort return error in mwSndOpenPort");
        /* @bug the loop gives back no ex_blk, and keeps no destroy's result.
         * each pass frees buf[i], and i is nch here, so every ring stays taken.
         * at two channels buf[2] lies past the array, where trns_blk[0] is.
         * result still holds sdPstmOpenPortMw's error, so each trns_blk given
         * back reports E1229. the GCC port gives back both blocks and the ring
         * of each channel, and tests each result */
        for (j = 0; j < nch; j++) {
#ifdef NONMATCHING
            result = sdMemBlkDestroy(sb->ex_blk[j]);
            if (result != SDE_ERR_NOTHING) {
                mwRnaErrCallFunc(
                    "E1229:sdMemBlkDestroy return error in mwSndOpenPort");
            }
            result = sdMemBlkDestroy(sb->trns_blk[j]);
#else
            sdMemBlkDestroy(sb->trns_blk[j]);
#endif
            if (result != SDE_ERR_NOTHING) {
                mwRnaErrCallFunc(
                    "E1229:sdMemBlkDestroy return error in mwSndOpenPort");
            }
#ifdef NONMATCHING
            mwSndBufDestroy(sb->buf[j]);
#else
            mwSndBufDestroy(sb->buf[i]);
#endif
        }
        return NULL;
    }
    sb->port = port;
    sb->num_chan = nch;
    sb->max_chan = nch;
    for (i = 0; i < sb->max_chan; i++) {
        result = sdPstmResetPrmMw(sb->port, i);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1227:sdPstmResetPrm return error in mwSndOpenPort");
        }
    }
    for (i = 0; i < sb->max_chan; i++) {
        result = sdPstmSetBasePrmMw(sb->port, i, MW_SB_SD_LVL_MAX, 0, 0, 0,
                                    MW_SB_SD_LVL_MAX);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1228:sdPstmSetBasePrmMw return error in mwSndOpenPort");
        }
    }
    sb->pad_nsmpl = 0;
    sb->vol = 0;
    sb->fx_ch = 0;
    sb->fx_lvl = MW_SB_FX_LVL_OPEN;
    sb->pitch_notes = 0;
    sb->pitch_cents = 0;
    sb->drct_lvl = 0;
    sb->used = 1;
    return sb;
}

void mwSbClosePort(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;
    Sint32 i;
    SDE_ERR result;

    if (sb != NULL) {
        for (i = 0; i < sb->max_chan; i++) {
            mwSndBufDestroy(sb->buf[i]);
            result = sdMemBlkDestroy(sb->trns_blk[i]);
            if (result != SDE_ERR_NOTHING) {
                mwRnaErrCallFunc(
                    "E1230:sdMemBlkDestroy return error in mwSndClosePort");
            }
        }
        for (i = 0; i < sb->max_chan; i++) {
            result = sdMemBlkDestroy(sb->ex_blk[i]);
            if (result != SDE_ERR_NOTHING) {
                mwRnaErrCallFunc(
                    "E1230:sdMemBlkDestroy return error in mwSndClosePort");
            }
        }
        for (i = 0; i < sb->max_chan; i++) {
            result = sdPstmResetPrmMw(sb->port, i);
            if (result != SDE_ERR_NOTHING) {
                mwRnaErrCallFunc(
                    "E1231:sdPstmResetPrm return error in mwSndClosePort");
            }
        }
        result = sdPstmClosePortMw(sb->port);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1232:sdPstmClosePort return error in mwSndClosePort");
        }
        sb->max_chan = 0;
        sb->num_chan = 0;
        memset(sb, 0, sizeof(*sb));
        sb->used = 0;
    }
}

void mwlSbFlushCmd(void *mwsnd, Sint32 playing)
{
    SDE_ERR result = sdSysFlushHostCmd();
    (void)mwsnd;
    (void)playing;

    if (result != SDE_ERR_NOTHING && result != SDE_ERR_DRV_BUSY) {
        mwRnaErrCallFunc(
            "E1241:sdSysFlushHostCmd return error mwSndPlay or mwSndStop");
    }
}

void mwSbPlay(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;
    Sint32 bits = sb->bit_per_smpl;
    Sint32 sfreq = sb->sfreq;
    SDE_PCM_TYPE type;
    SDE_ERR result;

#ifdef NONMATCHING
    /* the GCC port plays any other bits as 16-bit, where the @bug below leaves
     * type unset */
    type = SDE_PCM_TYPE_16BIT_LINEAR;
#endif
    /* @bug bits other than 16, 8 and 4 leave type unset when sdPstmPlayMw
     * reads it */
    /* NOLINTBEGIN(clang-diagnostic-sometimes-uninitialized) */
    if (bits == 16) {
        type = SDE_PCM_TYPE_16BIT_LINEAR;
    } else if (bits == 8) {
        type = SDE_PCM_TYPE_8BIT_LINEAR;
    } else if (bits == 4) {
        type = SDE_PCM_TYPE_4BIT_ADPCM;
    }
    /* NOLINTEND(clang-diagnostic-sometimes-uninitialized) */
    sb->bit_per_smpl = bits;
    result = sdPstmPlayMw(sb->port, type, sfreq, 0);
    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1233:sdPstmPlay return error in mwSndPlay");
    }
    mwlSbFlushCmd(sb, 1);
}

void mwSbStop(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;
    SDE_ERR result = sdPstmStopMw(sb->port);

    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1234:sdPstmStop return error in mwSndStop");
    }
    mwlSbFlushCmd(sb, 0);
}

Sint32 mwSbGetBufSize(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;

    return sb->ring_size / sb->bit_per_smpl * 8;
}

void mwSbSetNumChan(void *mwsnd, Sint32 nch)
{
    struct mw_sb *sb = mwsnd;
    Sint32 i;
    Sint32 a;
    Sint32 b;
    SDE_ERR result;

    sb->num_chan = nch;
    result = sdPstmSetUseChMw(sb->port, nch);
    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc(
            "E1240:sdPstmSetUseCh return error in mwSndSetNumChan");
    }
    mwSbSetVol(mwsnd, mwSbGetVol(mwsnd));
    if (nch == 1) {
        sb->pan[0] = 0;
        sb->pan[1] = 0;
    } else {
        sb->pan[0] = -MW_SB_PAN_MAX;
        sb->pan[1] = MW_SB_PAN_MAX;
    }
    for (i = 0; i < sb->num_chan; i++) {
        mwSbSetPan(mwsnd, i, sb->pan[i]);
    }
    mwSbGetExPrm(mwsnd, MW_SB_EX_PRM_FX, &a, &b);
    mwSbSetExPrm(mwsnd, MW_SB_EX_PRM_FX, a, b);
    mwSbGetExPrm(mwsnd, MW_SB_EX_PRM_PITCH, &a, &b);
    mwSbSetExPrm(mwsnd, MW_SB_EX_PRM_PITCH, a, b);
    mwSbGetExPrm(mwsnd, MW_SB_EX_PRM_DRCT_LVL, &a, &b);
    mwSbSetExPrm(mwsnd, MW_SB_EX_PRM_DRCT_LVL, a, b);
}

Sint32 mwSbGetPlayPos(void *mwsnd, Sint32 ch)
{
    struct mw_sb *sb = mwsnd;
    Uint32 flg = SDD_PORT_FLG_PLAY;
    Sint32 adr;
    Sint32 nsmpl;
    SDE_ERR result;

    sdPstmGetFlg(sb->port, 0, &flg);
    if (flg & SDD_PORT_FLG_PLAY) {
        result = sdPstmGetCurAdrMw(sb->port, ch, &adr);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1236:sdPstmGetCurAdr return error in mwSndGetPlayPos");
        }
        nsmpl = adr / sb->bit_per_smpl * 8;
    } else {
        nsmpl = 0;
    }
    return nsmpl;
}

void mwSbSetSfreq(void *mwsnd, Sint32 sfreq)
{
    struct mw_sb *sb = mwsnd;

    sb->sfreq = sfreq;
}

Sint32 mwSbGetSfreq(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;

    return sb->sfreq;
}

void mwSbSetBitPerSmpl(void *mwsnd, Sint32 bits)
{
    struct mw_sb *sb = mwsnd;

    sb->bit_per_smpl = bits;
}

Sint32 mwSbGetBitPerSmpl(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;

    return sb->bit_per_smpl;
}

void mwSbSetVol(void *mwsnd, Sint32 vol)
{
    struct mw_sb *sb = mwsnd;
    Sint32 lvl;
    Sint32 i;
    SDE_ERR result;

    if (vol <= MW_SB_VOL_MIN) {
        lvl = -MW_SB_SD_LVL_MAX;
    } else if (vol >= 0) {
        lvl = MW_SB_SD_LVL_MAX;
    } else {
        Sint32 scaled = (128 - (vol * 255)) / MW_SB_VOL_MIN;

        scaled = scaled * 255 / 168;
        scaled = scaled < MW_SB_SD_LVL_MAX ? scaled : MW_SB_SD_LVL_MAX;
        lvl = scaled > -MW_SB_SD_LVL_MAX ? scaled : -MW_SB_SD_LVL_MAX;
    }
    for (i = 0; i < sb->num_chan; i++) {
        result = sdPstmSetVolMw(sb->port, i, lvl, 0);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc("E1237:sdPstmSetVol return error in mwSndSetVol");
            return;
        }
    }
    sb->vol = vol;
}

Sint32 mwSbGetVol(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;

    return sb->vol;
}

void mwSbSetPan(void *mwsnd, Sint32 ch, Sint32 pan)
{
    struct mw_sb *sb = mwsnd;
    Sint8 sd_pan = pan * MW_SB_SD_LVL_MAX / MW_SB_PAN_MAX;
    SDE_ERR result = sdPstmSetPanMw(sb->port, ch, sd_pan, 0);

    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1238:sdPstmSetPan return error in mwSndSetPan");
    }
    sb->pan[ch] = pan;
}

Sint32 mwSbGetPan(void *mwsnd, Sint32 ch)
{
    struct mw_sb *sb = mwsnd;

    return sb->pan[ch];
}

void mwlSbSetFx(void *mwsnd, Sint32 ch, Sint32 lvl)
{
    struct mw_sb *sb = mwsnd;
    Sint32 sd_lvl;
    Sint32 i;
    SDE_ERR result;

    if (lvl < MW_SB_LVL_MIN) {
        sd_lvl = -MW_SB_SD_LVL_MAX;
    } else if (lvl >= 0) {
        sd_lvl = MW_SB_SD_LVL_MAX;
    } else {
        sd_lvl = (lvl * 256 / 45) + MW_SB_SD_LVL_MAX;
    }
    for (i = 0; i < sb->num_chan; i++) {
        result = sdPstmSetFxChMw(sb->port, i, ch, sd_lvl);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1245:sdPstmSetFxCh return error in mwSndSetExPrm");
        }
    }
    sb->fx_ch = ch;
    sb->fx_lvl = lvl;
}

void mwlSbGetFx(void *mwsnd, Sint32 *ch, Sint32 *lvl)
{
    struct mw_sb *sb = mwsnd;

    *ch = sb->fx_ch;
    *lvl = sb->fx_lvl;
}

void mwlSbSetPitch(void *mwsnd, Sint32 notes, Sint32 cents)
{
    struct mw_sb *sb = mwsnd;
    Sint32 pitch;
    Sint32 coarse;
    Sint32 fine;
    Sint32 i;
    SDE_ERR result;

    notes = notes < MW_SB_PITCH_NOTES_MAX ? notes : MW_SB_PITCH_NOTES_MAX;
    notes = notes > -MW_SB_PITCH_NOTES_MAX ? notes : -MW_SB_PITCH_NOTES_MAX;
    coarse = notes * 256;
    cents = cents < MW_SB_PITCH_CENTS_MAX ? cents : MW_SB_PITCH_CENTS_MAX;
    cents = cents > -MW_SB_PITCH_CENTS_MAX ? cents : -MW_SB_PITCH_CENTS_MAX;
    fine = cents * 256 / 100;
    pitch = coarse + fine;
    for (i = 0; i < sb->num_chan; i++) {
        result = sdPstmSetPitchMw(sb->port, i, pitch, 0);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1239:sdPstmSetPitch return error in mwSndSetExPrm");
        }
    }
    sb->pitch_notes = notes;
    sb->pitch_cents = cents;
}

void mwlSbGetPitch(void *mwsnd, Sint32 *notes, Sint32 *cents)
{
    struct mw_sb *sb = mwsnd;

    *notes = sb->pitch_notes;
    *cents = sb->pitch_cents;
}

void mwlSbSetDrctLvl(void *mwsnd, Sint32 lvl)
{
    struct mw_sb *sb = mwsnd;
    Sint32 sd_lvl;
    Sint32 i;
    SDE_ERR result;

    if (lvl < MW_SB_LVL_MIN) {
        sd_lvl = -MW_SB_SD_LVL_MAX;
    } else if (lvl >= 0) {
        sd_lvl = MW_SB_SD_LVL_MAX;
    } else {
        sd_lvl = lvl * 3;
    }
    for (i = 0; i < sb->num_chan; i++) {
        result = sdPstmSetDrctLevMw(sb->port, i, sd_lvl);
        if (result != SDE_ERR_NOTHING) {
            mwRnaErrCallFunc(
                "E1247:sdPstmSetDrctLev return error in mwSndSetExPrm");
        }
    }
    sb->drct_lvl = lvl;
}

Sint32 mwlSbGetDrctLvl(void *mwsnd)
{
    struct mw_sb *sb = mwsnd;

    return sb->drct_lvl;
}

void mwSbSetExPrm(void *mwsnd, Sint32 kind, Sint32 a, Sint32 b)
{
    if (kind == MW_SB_EX_PRM_FX) {
        mwlSbSetFx(mwsnd, a, b);
    } else if (kind == MW_SB_EX_PRM_PITCH) {
        mwlSbSetPitch(mwsnd, a, b);
    } else if (kind == MW_SB_EX_PRM_DRCT_LVL) {
        mwlSbSetDrctLvl(mwsnd, a);
    }
}

void mwSbGetExPrm(void *mwsnd, Sint32 kind, Sint32 *a, Sint32 *b)
{
    if (kind == MW_SB_EX_PRM_FX) {
        mwlSbGetFx(mwsnd, a, b);
    } else if (kind == MW_SB_EX_PRM_PITCH) {
        mwlSbGetPitch(mwsnd, a, b);
    } else if (kind == MW_SB_EX_PRM_DRCT_LVL) {
        *a = mwlSbGetDrctLvl(mwsnd);
        *b = 0;
    } else {
        *a = 0;
        *b = 0;
    }
}

void mwlSbTrnsDat(struct mw_sb *sb, Sint32 ch, Sint32 ofs, void *src,
                  Sint32 nsmpl)
{
    SDE_ERR result;
    Sint32 size;
    Sint32 adr;

    size = nsmpl * sb->bit_per_smpl / 8;
    mwg_sb_tcnt[0] = 0;
    result = sdMemBlkSetPrm(sb->trns_blk[ch], src, size, NULL, NULL);
    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1242:sdMemBlkSetPrm return error in mwSndTrns");
        return;
    }
    adr = sb->ring_adr[ch] + (ofs * sb->bit_per_smpl / 8);
    mwg_sb_tcnt[1] = 0;
    result = sdMemBlkTransfer(sb->trns_blk[ch], adr);
    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1243:sdMemBlkTransfer return error in mwSndTrns");
    }
    mwg_sb_tcnt[2] = 0;
}

void mwlSbTrnsEx(struct mw_sb *sb, Sint32 ch, Sint32 ofs, void *src)
{
    SDE_ERR result =
        sdMemBlkSetPrm(sb->ex_blk[ch], src, MW_SB_EX_SIZE, NULL, NULL);

    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1242:sdMemBlkSetPrm return error in mwSndTrns");
        return;
    }
    result = sdMemBlkTransfer(sb->ex_blk[ch],
                              sb->ring_adr[ch] + (ofs * sb->bit_per_smpl / 8));
    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1243:sdMemBlkTransfer return error in mwSndTrns");
    }
}

void mwSbTrns(void *mwsnd, Sint32 ch, Sint32 ofs, void *src, Sint32 nsmpl)
{
    struct mw_sb *sb = mwsnd;

    mwlSbTrnsDat(sb, ch, ofs, src, nsmpl);
    if (ofs == 0) {
        Sint32 end = ofs + (sb->ring_size / sb->bit_per_smpl * 8);

        mwlSbTrnsEx(sb, ch, end, src);
    }
}

Sint32 mwSbGetTrnsStat(void *mwsnd, Sint32 ch)
{
    struct mw_sb *sb = mwsnd;
    SDE_MEMBLK_STAT stat;
    Sint32 mask;
    SDE_ERR result;

    mwRnaLockCs(&mask);
    sdMemBlkServer();
    mwRnaUnlockCs(&mask);
    result = sdMemBlkGetStat(sb->trns_blk[ch], &stat);
    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc(
            "E1244:sdMemBlkGetStat return error in mwSndGetTrnsStat");
    }
    return stat;
}

void mwlSbCopySndToWrk(struct mw_sb *sb, Sint32 ch, void *dst, Sint32 ofs,
                       Sint32 nsmpl)
{
    Sint32 bits;
    Sint32 adr = (ofs * (bits = sb->bit_per_smpl) / 8) + sb->ring_adr[ch];
    Sint32 size = nsmpl * bits / 8;
    SDE_ERR result = sdMoveSndMemToWrkMem(adr, dst, size);

    if (result != SDE_ERR_NOTHING) {
        mwRnaErrCallFunc("E1227:sdMoveSndMemToWrkMem return error");
    }
}

void mwlSbAlign256(struct mw_sb *sb, Sint32 ch, Sint32 nsmpl)
{
    Sint32 block = MW_SB_BLOCK_SIZE / sb->bit_per_smpl * 8;
    Sint32 rest;
    Sint32 read;
    Sint32 write;
    Sint32 i;
    Sint32 num;
    Uint8 *buf[2];

    rest = nsmpl % block;
    if (rest > 0) {
        Uint8 *base;

        buf[0] = base = mwg_sb_pbuf;
        read = write = 0;
        mwlSbCopySndToWrk(sb, ch, buf[0], read, rest);
        read += rest;
#ifdef NONMATCHING
        /* block counts samples, not bytes. the GCC port starts the second
         * buffer MW_SB_BLOCK_SIZE bytes in, past the first at every width */
        buf[1] = base + MW_SB_BLOCK_SIZE;
#else
        buf[1] = base + block;
#endif
        for (i = 0; i < MW_SB_BLOCK_NUM; i++) {
            if (i == MW_SB_BLOCK_NUM - 1) {
                num = block - rest;
            } else {
                num = block;
            }
            mwlSbCopySndToWrk(sb, ch, buf[1], read, num);
            mwlSbTrnsDat(sb, ch, write, buf[1], num);
            read += num;
            write += num;
        }
        mwlSbTrnsDat(sb, ch, write, buf[0], rest);
    }
}

void mwlSbCalcNumTrans(Sint32 nsmpl, Sint32 nblock, Sint32 *num)
{
    Sint32 divisor;
    (void)nsmpl;

    if (nblock == 0) {
        *num = 0;
        return;
    } else {
        for (*num = 1, divisor = 2; *num <= MW_SB_BLOCK_NUM; divisor *= 2) {
            if (nblock % divisor != 0) {
                break;
            }
            *num *= 2;
        }
    }
}

void mwlSbReplaceDat(struct mw_sb *sb, Sint32 ch, Sint32 shift, Sint32 num)
{
    Sint32 block = MW_SB_BLOCK_SIZE / sb->bit_per_smpl * 8;
    Uint8 *base;
    Sint32 at[2];
    Uint8 *buf[2];
    Uint8 *swap;
    Sint32 i;
    Sint32 j;
    Sint32 moves;
    Sint32 ofs;

    buf[0] = base = mwg_sb_pbuf;
    buf[1] = base + MW_SB_BLOCK_SIZE;
    for (i = 0; i < num; i++) {
        at[0] = (shift + i) % MW_SB_BLOCK_NUM;
        ofs = at[0] * block;
        mwlSbCopySndToWrk(sb, ch, buf[0], ofs, block);
        moves = MW_SB_BLOCK_NUM / num;
        for (j = 0; j < moves; j++) {
            at[1] = (at[0] - shift + MW_SB_BLOCK_NUM) % MW_SB_BLOCK_NUM;
            ofs = at[1] * block;
            mwlSbCopySndToWrk(sb, ch, buf[1], ofs, block);
            mwlSbTrnsDat(sb, ch, ofs, buf[0], block);
            at[0] = at[1];
            swap = buf[0];
            buf[0] = buf[1];
            buf[1] = swap;
        }
    }
}

Sint32 mwSbAdjstBufPause(void *mwsnd, Sint32 nsmpl, Sint32 *adjusted)
{
    struct mw_sb *sb = mwsnd;
    SDE_MEMBLK_TRANSFER_MODE mode;
    Sint32 block;
    Sint32 nblock;
    Sint32 rest;
    Sint32 i;
    Sint32 num;
    Sint32 shift;

    sdMemBlkGetTransferMode(&mode);
    sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE_CPU);
    block = MW_SB_BLOCK_SIZE / sb->bit_per_smpl * 8;
    i = 0;
    nblock = nsmpl / block;
    rest = (block - (nsmpl % block)) % block;
    for (; i < sb->num_chan; i++) {
        shift = nblock;
        sb->pad_nsmpl = rest;
        if (sb->pad_nsmpl > 0) {
            shift++;
        }
        mwlSbCalcNumTrans(nsmpl, shift, &num);
        mwlSbReplaceDat(sb, i, shift, num);
    }
    sdMemBlkSetTransferMode(mode);
    *adjusted = nsmpl + sb->pad_nsmpl;
    return sb->pad_nsmpl;
}

Sint32 mwSbAdjstBufDscrd(void *mwsnd, Sint32 nsmpl)
{
    struct mw_sb *sb = mwsnd;
    Sint32 nblock;
    Sint32 block = MW_SB_BLOCK_SIZE / sb->bit_per_smpl * 8;
    Sint32 num;
    Sint32 i;
    Sint32 result;
    SDE_MEMBLK_TRANSFER_MODE mode;

    nblock = nsmpl / block;
    if (nblock <= 0) {
        return 0;
    }
    sb->pad_nsmpl = block - (nsmpl % block);
    mwlSbCalcNumTrans(nsmpl, nblock, &num);
    sdMemBlkGetTransferMode(&mode);
    sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE_CPU);
    for (i = 0; i < sb->num_chan; i++) {
        mwlSbReplaceDat(sb, i, nblock, num);
    }
    sdMemBlkSetTransferMode(mode);
    result = nblock * block;
    return result;
}

struct mw_sblib_vtbl *mwSndGetLibHn(void)
{
    return &mwg_sblib_vtbl;
}
