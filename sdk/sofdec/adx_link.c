/* seamless playback. a player decodes the files queued on its LSC, the linking
 * stream controller. the LSC reads the files one after another into one
 * joint */
#define ADXERR_LEGACY_CALL
#include <sofdec.h>

Sint32 LSC_EntryFname(void *lsc, char *name);
void LSC_SetFlowLimit(void *lsc, Sint32 bytes);
void LSC_Start(void *lsc);
void LSC_Stop(void *lsc);
void LSC_SetLpFlg(void *lsc, Sint32 flag);
Sint32 LSC_GetNumStm(void *lsc);

void ADXT_EntryFname(ADXT adxt, char *fname)
{
    void *lsc = adxt->lsc;

    if (LSC_EntryFname(lsc, fname) < 0) {
        /* @bug ADXERR_CallErrFunc reads the arguments after fmt from the
         * stack, where this unprototyped call doesn't put fname. the message
         * takes a stack word the call never wrote in place of the name */
        ADXERR_CallErrFunc("E0010601:Can't entry file'%s'", fname);
    }
}

void ADXT_StartSeamless(ADXT adxt)
{
    void *lsc = adxt->lsc;
    Sint32 i;

    adxt_stop(adxt);
    ADXCRS_Lock();
    for (i = 0; i < adxt->maxnch; i++) {
        SJ_Reset(adxt->sjo[i]);
    }
    adxt->sji = adxt->sjf;
    SJ_Reset(adxt->sji);
    ADXSJD_SetInSj(adxt->sjd, adxt->sji);
    ADXSJD_Start(adxt->sjd);
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->pmode = ADXT_PMODE_LSC;
    LSC_SetFlowLimit(lsc, adxt->minsct * ADXT_SCT_SIZE);
    LSC_Start(lsc);
    adxt->lpcnt = 0;
    adxt->scan_next = 1;
    ADXCRS_Unlock();
}

void ADXT_SetSeamlessLpFlg(ADXT adxt, Sint32 flag)
{
    void *lsc = adxt->lsc;

    LSC_SetLpFlg(lsc, flag);
}

void ADXT_StartSeamlessFname(ADXT adxt, char *fname)
{
    LSC_Stop(adxt->lsc);
    ADXT_EntryFname(adxt, fname);
    ADXT_SetLpFlg(adxt, 1);
    ADXT_StartSeamless(adxt);
}

void adxt_2993ac(void)
{
}

Sint32 ADXT_GetNumStm(ADXT adxt)
{
    return LSC_GetNumStm(adxt->lsc);
}
