/* ADX talk's players: their creation, starts, stops and settings, and the
 * server that runs them */
#include <mw_rna.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <sj.h>
#include <sofdec.h>
#include <string.h>

#define ADXT_WORK_ALIGN 32
/* the bytes past the input ring's end that mirror its start */
#define ADXT_IBUF_XLEN 36
/* each output ring's size, and the distance from one channel's ring to the
 * next, in samples. the ring's extra samples fill the gap between them */
#define ADXT_OBUF_SIZE 0x2000
#define ADXT_OBUF_DIST 0x2020
/* the bytes nch channels' output rings take */
#define ADXT_CALC_OBUFSIZE(nch) (ADXT_OBUF_DIST * (nch) * sizeof(short))
/* the sector a disc stream's reads stop at until its header is read */
#define ADXT_PREP_RDSCT 25
/* pmode for a stream from the disc */
#define ADXT_PMODE_FNAME 0
/* svrfreq until ADXT_SetSvrFreq sets it: the server's calls a second */
#define ADXT_DEF_SVRFREQ 60
#define ADXT_DEF_OUTVOL 0
/* minsct until ADXT_SetReloadSct or ADXT_SetReloadTime sets it, as a fraction
 * of maxsct */
#define ADXT_DEF_RELOAD_RATIO 0.85
/* pmode for a stream from the caller's joint */
#define ADXT_PMODE_SJ 3
/* the passes of the empty loop ADXT_Pause waits in after it turns the sound
 * output's play off */
#define PAUSE_WAIT 500000
#define PAUSE_BUF_RESULT 0x4000
/* the bits of an output ring's word, which can pack several samples */
#define ADXT_WORD_BITS 16
#define ADXT_CENTIS_PER_SEC 100.0F

void *LSC_Create(SJ sj);
void LSC_Destroy(void *lsc);
void LSC_Stop(void *lsc);
void LSC_ExecServer(void);
void adx_meter_destroy(struct adx_meter *meter);

/* the ticks of timer 0 that the last ADXT_ExecServer took. adxt_svrcnt times
 * the whole pass, and adxt_svrcnt_hndl its players and LSC_ExecServer. each
 * other one times the server it names */
static long adxt_svrcnt = 0;
static long adxt_svrcnt_sjd = 0;
static long adxt_svrcnt_rna = 0;
static long adxt_svrcnt_adxf = 0;
static long adxt_svrcnt_adxstm = 0;
static long adxt_svrcnt_hndl = 0;

ADXT ADXT_Create(long maxnch, void *work, long worksize)
{
    ADXT adxt;
    char *buf;
    long size;
    long i;

    buf = (char *)(((unsigned long)work + (ADXT_WORK_ALIGN - 1)) &
                   ~(ADXT_WORK_ALIGN - 1));
    size = worksize - (buf - (char *)work);
    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        if (adxt_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXT_MAX_OBJ) {
        return NULL;
    }
    adxt = &adxt_obj[i];
    memset(adxt, 0, sizeof(ADX_TALK));
    adxt->maxnch = maxnch;
    adxt->ibuf = (Sint8 *)(buf + ADXT_CALC_OBUFSIZE(maxnch));
    adxt->ibuflen = (size - ADXT_CALC_OBUFSIZE(maxnch) - ADXT_IBUF_XLEN) /
                    ADXT_SCT_SIZE * ADXT_SCT_SIZE;
    adxt->ibufxlen = ADXT_IBUF_XLEN;
    adxt->obuf = (short *)buf;
    adxt->obufsize = ADXT_OBUF_SIZE;
    adxt->obufdist = ADXT_OBUF_DIST;
    adxt->sji = NULL;
    adxt->sjf = SJRBF_Create((char *)adxt->ibuf, adxt->ibuflen, adxt->ibufxlen);
    if (adxt->sjf == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    for (i = 0; i < maxnch; i++) {
        adxt->sjo[i] =
            SJRBF_Create((char *)(adxt->obuf + (adxt->obufdist * i)),
                         adxt->obufsize * sizeof(short),
                         (adxt->obufdist - adxt->obufsize) * sizeof(short));
        if (adxt->sjo[i] == NULL) {
            ADXT_Destroy(adxt);
            return NULL;
        }
    }
    if ((adxt->sjd = ADXSJD_Create(adxt->sjf, maxnch, adxt->sjo)) == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    if ((adxt->rna = ADXRNA_Create(adxt->sjo, maxnch)) == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    if ((adxt->lsc = LSC_Create(adxt->sjf)) == NULL) {
        ADXT_Destroy(adxt);
        return NULL;
    }
    adxt->svrfreq = ADXT_DEF_SVRFREQ;
    adxt->maxsct = adxt->ibuflen / ADXT_SCT_SIZE;
    adxt->minsct = adxt->maxsct * ADXT_DEF_RELOAD_RATIO;
    adxt->outvol = ADXT_DEF_OUTVOL;
    for (i = 0; i < maxnch; i++) {
        adxt->outpan[i] = ADXT_PAN_AUTO;
    }
    adxt->lpflg = 1;
    adxt->trp = 0;
    adxt->wpos = 0;
    adxt->mofst = 0;
    adxt->ercode = 0;
    adxt->edecpos = 0;
    adxt->edeccnt = 0;
    adxt->eshrtcnt = 0;
    adxt->autorcvr = ADXT_RMODE_STOP;
    adxt->pause_flag = 0;
    adxt->time_offset = 0;
    adxt->scan_next = 1;
    adxt->used = 1;
    return adxt;
}

void ADXT_Destroy(ADXT adxt)
{
    long i;

    if (adxt == NULL) {
        return;
    }
    if (adxt->used == 1) {
        ADXT_Stop(adxt);
    }
    if (adxt->rna != NULL) {
        ADXRNA_Destroy(adxt->rna);
    }
    if (adxt->sjd != NULL) {
        ADXSJD_Destroy(adxt->sjd);
    }
    if (adxt->stm != NULL) {
        ADXSTM_Close(adxt->stm);
    }
    ADXCRS_Lock();
    if (adxt->lsc != NULL) {
        LSC_Destroy(adxt->lsc);
    }
    if (adxt->sjf != NULL) {
        SJ_Destroy(adxt->sjf);
    }
    for (i = 0; i < adxt->maxnch; i++) {
        if (adxt->sjo[i] != NULL) {
            SJ_Destroy(adxt->sjo[i]);
        }
        if (adxt->sj_in[i] != NULL) {
            SJ_Destroy(adxt->sj_in[i]);
        }
        if (adxt->sj_out[i] != NULL) {
            SJ_Destroy(adxt->sj_out[i]);
        }
    }
    if (adxt->meter != NULL) {
        adx_meter_destroy(adxt->meter);
    }
    memset(adxt, 0, sizeof(ADX_TALK));
    adxt->used = 0;
    ADXCRS_Unlock();
}

void ADXT_DestroyAll(void)
{
    ADXT adxt;
    long i;

    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        adxt = &adxt_obj[i];
        if (adxt->used == 1) {
            ADXT_Destroy(adxt);
        }
    }
}

void ADXT_FinishAll(void)
{
    ADXT_DestroyAll();
}

void adxt_start_sj(ADXT adxt, SJ sj)
{
    long i;

    for (i = 0; i < adxt->maxnch; i++) {
        SJ_Reset(adxt->sjo[i]);
    }
    ADXSJD_SetInSj(adxt->sjd, sj);
    adxt->sji = sj;
    ADXSJD_Start(adxt->sjd);
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->lpcnt = 0;
    adxt->pstready_flag = 0;
    adxt->eos_sector = ADXT_NO_EOS;
    adxt->trap_samples = ADXT_NO_TRAP;
}

void adxt_start_stm(ADXT adxt)
{
    ADXSTM_SetBufSize(adxt->stm, adxt->minsct * ADXT_SCT_SIZE,
                      adxt->maxsct * ADXT_SCT_SIZE);
    ADXSTM_SetEos(adxt->stm, ADXT_PREP_RDSCT);
    ADXSTM_Start(adxt->stm);
    adxt_start_sj(adxt, adxt->sjf);
    adxt->pmode = ADXT_PMODE_FNAME;
}

void ADXT_StartSj(ADXT adxt, SJ sj)
{
    long i;

    ADXT_Stop(adxt);
    ADXCRS_Lock();
    for (i = 0; i < adxt->maxnch; i++) {
        SJ_Reset(adxt->sjo[i]);
    }
    ADXSJD_SetInSj(adxt->sjd, sj);
    adxt->sji = sj;
    ADXSJD_Start(adxt->sjd);
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->pmode = ADXT_PMODE_SJ;
    adxt->lpcnt = 0;
    adxt->scan_next = 1;
    ADXCRS_Unlock();
}

void adxt_stop(ADXT adxt)
{
    ADXCRS_Lock();
    ADXRNA_SetTransSw(adxt->rna, 0);
    ADXRNA_SetPlaySw(adxt->rna, 0);
    ADXSJD_Stop(adxt->sjd);
    if (adxt->stm != NULL) {
        ADXSTM_Stop(adxt->stm);
        ADXSTM_Close(adxt->stm);
        if (adxt->sji != NULL) {
            SJ_Reset(adxt->sji);
        }
        adxt->stm = NULL;
    }
    if (adxt->pmode == ADXT_PMODE_MEM && adxt->sji != NULL) {
        SJ_Destroy(adxt->sji);
    }
    adxt->sji = NULL;
    adxt->stat = ADXT_STAT_STOP;
    ADXCRS_Unlock();
}

void ADXT_Stop(ADXT adxt)
{
    if (adxt->pmode == ADXT_PMODE_LSC) {
        LSC_Stop(adxt->lsc);
        if (adxt->sji != NULL) {
            SJ_Reset(adxt->sji);
        }
    }
    adxt_stop(adxt);
}

long ADXT_GetStat(ADXT adxt)
{
    return adxt->stat;
}

void ADXT_GetTime(ADXT adxt, long *ncount, long *tscale)
{
    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        ADXRNA_GetTime(adxt->rna, ncount, tscale);
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        *ncount = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        *tscale = ADXSJD_GetSfreq(adxt->sjd);
        *ncount *= ADXT_WORD_BITS / ADXSJD_GetOutBps(adxt->sjd);
    } else {
        *ncount = 0;
        *tscale = 1;
    }
    *ncount += adxt->time_offset;
}

long ADXT_GetTimeCenti(ADXT adxt)
{
    long ncount;
    long tscale;

    ADXT_GetTime(adxt, &ncount, &tscale);
    return ((float)ncount / (float)tscale) * ADXT_CENTIS_PER_SEC;
}

long ADXT_GetNumSmpl(ADXT adxt)
{
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetTotalNumSmpl(adxt->sjd);
    }
    return 0;
}

long ADXT_GetSfreq(ADXT adxt)
{
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetSfreq(adxt->sjd);
    }
    return 0;
}

long ADXT_GetNumChan(ADXT adxt)
{
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetNumChan(adxt->sjd);
    }
    return 0;
}

long ADXT_GetHeaderLen(ADXT adxt)
{
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetHeaderLen(adxt->sjd);
    }
    return 0;
}

long ADXT_GetBps(ADXT adxt)
{
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetBps(adxt->sjd);
    }
    return 0;
}

void ADXT_SetOutPan(ADXT adxt, long ch, long pan)
{
    adxt->outpan[ch] = pan;
    if (ch < adxt->maxnch) {
        ADXRNA_SetOutPan(adxt->rna, ch, pan);
    } else {
        ADXERR_CallErrFunc("E8101208: parameter error (ADXT_SetOutPan)");
    }
}

long ADXT_GetOutPan(ADXT adxt, long ch)
{
    return adxt->outpan[ch];
}

void ADXT_SetOutVol(ADXT adxt, long vol)
{
    adxt->outvol = vol;
    ADXRNA_SetOutVol(adxt->rna, vol);
}

long ADXT_GetOutVol(ADXT adxt)
{
    return adxt->outvol;
}

void ADXT_SetSvrFreq(ADXT adxt, long freq)
{
    adxt->svrfreq = freq;
}

void ADXT_SetReloadTime(ADXT adxt, long nch, long sfreq, float seconds)
{
    long nsct;
    long maxsct;

    nsct = (long)(sfreq * seconds) / ADXT_BLK_SMPL * nch * ADXT_BLK_LEN;
    nsct /= ADXT_SCT_SIZE;
    maxsct = adxt->maxsct;
    if (nsct >= maxsct) {
        nsct = maxsct;
    }
    adxt->minsct = nsct;
}

void ADXT_SetReloadSct(ADXT adxt, long minsct)
{
    adxt->minsct = minsct;
}

long ADXT_GetNumSctIbuf(ADXT adxt)
{
    if (adxt->sji != NULL) {
        return SJ_GetNumData(adxt->sji, SJ_LIN_DATA) / ADXT_SCT_SIZE;
    }
    return 0;
}

/* the seconds of sound in the input joint's whole blocks. it returns 0 while
 * the player is stopped or reading its header, or with no input joint */
float ADXT_GetTimeIbuf(ADXT adxt)
{
    long ndata;
    long nch;
    float sfreq;
    float seconds = 0.0F;

    if (ADXT_GetStat(adxt) >= ADXT_STAT_PREP && adxt->sji != NULL) {
        ndata = SJ_GetNumData(adxt->sji, SJ_LIN_DATA);
        nch = ADXT_GetNumChan(adxt);
        sfreq = ADXT_GetSfreq(adxt);
        seconds = (float)(ndata / (nch * ADXT_BLK_LEN) * ADXT_BLK_SMPL) /
                  (float)sfreq;
    }
    return seconds;
}

long ADXT_IsIbufSafety(ADXT adxt)
{
    long ndata;

    if (adxt->sji != NULL) {
        ndata = SJ_GetNumData(adxt->sji, SJ_LIN_DATA);
        if (ndata >= adxt->minsct * ADXT_SCT_SIZE) {
            return 1;
        }
    }
    return 0;
}

void ADXT_SetAutoRcvr(ADXT adxt, long rmode)
{
    adxt->autorcvr = rmode;
}

long ADXT_IsCompleted(ADXT adxt)
{
    if (adxt->stat == ADXT_STAT_PLAYEND) {
        return 1;
    }
    return 0;
}

void ADXT_ExecServer(void)
{
    register long t0;
    register long t1;
    long t2;
    long t3;
    register long t4;
    long t5;
    ADXT adxt;
    long i;
    long now;

    now = syTmrGetCount();
    t0 = now;
    ADXSJD_ExecServer();
    t1 = syTmrGetCount();
    adxt_svrcnt_sjd = syTmrDiffCount(t0, t1);
    ADXRNA_ExecServer();
    t2 = syTmrGetCount();
    adxt_svrcnt_rna = syTmrDiffCount(t1, t2);
    ADXF_ExecServer();
    t3 = syTmrGetCount();
    adxt_svrcnt_adxf = syTmrDiffCount(t2, t3);
    ADXSTM_ExecServer();
    t4 = syTmrGetCount();
    adxt_svrcnt_adxstm = syTmrDiffCount(t3, t4);
    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        adxt = &adxt_obj[i];
        if (adxt->used == 1) {
            ADXT_ExecHndl(adxt);
        }
    }
    LSC_ExecServer();
    t5 = syTmrGetCount();
    adxt_svrcnt_hndl = syTmrDiffCount(t4, t5);
    adxt_svrcnt = syTmrDiffCount(t0, t5);
}

long ADXT_GetErrCode(ADXT adxt)
{
    return adxt->ercode;
}

void ADXT_ClearErrCode(ADXT adxt)
{
    adxt->ercode = 0;
    adxt->edecpos = 0;
    adxt->edeccnt = 0;
    adxt->eshrtcnt = 0;
}

long ADXT_GetLpCnt(ADXT adxt)
{
    return adxt->lpcnt;
}

void ADXT_SetLpFlg(ADXT adxt, long flg)
{
    adxt->lpflg = flg;
}

SJ ADXT_GetInputSj(ADXT adxt)
{
    return adxt->sji;
}

void ADXT_SetWaitPlayStart(ADXT adxt, long flg)
{
    adxt->pstwait_flag = flg;
}

long ADXT_IsReadyPlayStart(ADXT adxt)
{
    return adxt->pstready_flag;
}

/* pause_flag takes sw whatever the state. a player paused before it plays
 * starts with its sound output off */
void ADXT_Pause(ADXT adxt, long sw)
{
    long stat;
    long i;

    stat = ADXT_GetStat(adxt);
    adxt->pause_flag = sw;
    if (stat == ADXT_STAT_PLAYING || stat == ADXT_STAT_DECEND) {
        if (sw == 1) {
            ADXRNA_SetPlaySw(adxt->rna, 0);
            for (i = 0; i < PAUSE_WAIT; i++) {
            }
            mwRnaAdjustBuf(adxt->rna);
        } else {
            ADXRNA_SetPlaySw(adxt->rna, 1);
        }
    }
}

void ADXT_SetDirectLevel(ADXT adxt, long level)
{
    mwRnaSetDirectLevel(adxt->rna, level);
}

long ADXT_GetDirectLevel(ADXT adxt)
{
    return mwRnaGetDirectLevel(adxt->rna);
}

void ADXT_SetFx(ADXT adxt, long fxch, long fxlvl)
{
    mwRnaSetFx(adxt->rna, fxch, fxlvl);
}

void ADXT_GetFx(ADXT adxt, long *fxch, long *fxlvl)
{
    mwRnaGetFx(adxt->rna, fxch, fxlvl);
}

void ADXT_SetFilter(ADXT adxt, long coff, long q)
{
    mwRnaSetFilter(adxt->rna, coff, q);
}

void ADXT_GetFilter(ADXT adxt, long *coff, long *q)
{
    mwRnaGetFilter(adxt->rna, coff, q);
}

void ADXT_SetTranspose(ADXT adxt, long transps, long detune)
{
    mwRnaSetPitch(adxt->rna, transps, detune);
}

void ADXT_GetTranspose(ADXT adxt, long *transps, long *detune)
{
    mwRnaGetPitch(adxt->rna, transps, detune);
}

void ADXT_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj)
{
    ADXERR_EntryErrFunc(func, obj);
}

long ADXT_SetPauseBuf(void)
{
    return PAUSE_BUF_RESULT;
}

/* drop up to nsmpl samples of a paused player's sound output through
 * ADXRNA_DiscardData, and return the count dropped. it then runs
 * ADXT_ExecServer, a pass over every player. for a player not paused it drops
 * nothing, and returns 0 */
long ADXT_DiscardSmpl(ADXT adxt, long nsmpl)
{
    long ndiscard;

    if (adxt->pause_flag == 0) {
        return 0;
    }
    ndiscard = ADXRNA_DiscardData(adxt->rna, nsmpl);
    ADXT_ExecServer();
    return ndiscard;
}

void ADXT_SetTimeOffset(ADXT adxt, long offset)
{
    adxt->time_offset = offset;
}

void ADXT_SetScanNext(ADXT adxt, long flag)
{
    adxt->scan_next = flag;
}

long ADXT_GetScanNext(ADXT adxt)
{
    return adxt->scan_next;
}

void ADXT_EntryPcmFunc(ADXT adxt, ADXSJD_PCM_FUNC func, void *obj)
{
    ADXSJD_EntryPcmFunc(adxt->sjd, func, obj);
}
