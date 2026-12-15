#include <sd_work.h>
#include <sg_sd.h>

SDE_ERR sdShotGetStat(SDSHOT handle, SDS_SHOT_STAT *shot_stat)
{
    SDE_ERR result = SDE_ERR_NOTHING;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (shot_stat == NULL) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    }
    shot_stat->rsv = 0;
    shot_stat->rsv2 = 0;
    sdShotGetErr(handle, &shot_stat->m_Err);
    sdShotGetFlg(handle, &shot_stat->m_Flg);
    sdShotGetVol(handle, &shot_stat->m_Vol);
    sdShotGetPan(handle, &shot_stat->m_Pan);
    sdShotGetPitch(handle, &shot_stat->m_Pitch);
    sdShotGetFxLev(handle, &shot_stat->m_FxLev);
    sdShotGetDrctLev(handle, &shot_stat->m_DrctLev);
    sdShotGetCurAdr(handle, &shot_stat->m_CurAdr);
    sdShotGetTotalSmpFrame(handle, &shot_stat->m_TotalSmpFrame);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotGetStat, result);
    }
    return result;
}
