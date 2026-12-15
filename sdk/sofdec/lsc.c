/* CRI's linking stream controller: handles that read a queue of files, one
 * after another, into one stream joint */
#include <lsc_fs.h>
#include <cri_lsc.h>
#include <lsc_crs.h>
#include <lsc_err.h>
#include <lsc_ini.h>
#include <lsc_svr.h>
#include <sg_xpt.h>
#include <sj.h>
#include <string.h>

/* the library exports this function, though no header of the SDK declares it */
/* NOLINTBEGIN(misc-use-internal-linkage) */
LSC lsc_Alloc(void);
/* NOLINTEND(misc-use-internal-linkage) */

/* the greatest stream ID. the ID after it is 0 */
#define SID_MAX 0x7fffffff
/* bufmin until LSC_SetFlowLimit sets it, in tenths of the joint's free bytes
 * at LSC_Create */
#define LSC_DEF_FLOW_TENTHS 8

LSC_STATFN lsc_stat_func = NULL;
void *lsc_stat_obj1 = NULL;
void *lsc_stat_obj2 = NULL;

/* the first handle that isn't in use, or null */
LSC lsc_Alloc(void)
{
    LSC lsc = NULL;
    Sint32 i;

    for (i = 0; i < LSC_OBJ_MAX; i++) {
        if (lsc_obj[i].used == FALSE) {
            lsc = &lsc_obj[i];
            break;
        }
    }
    return lsc;
}

LSC LSC_Create(register SJ sj)
{
    Sint32 mask;
    register LSC lsc;
    LSC_SINFO *sinfo;

    if (sj == NULL) {
        LSC_CallErrFunc("E0001: Illigal parameter=sj (LSC_Create)");
        return NULL;
    }
    LSC_LockCrs(&mask);
    lsc = lsc_Alloc();
    if (lsc == NULL) {
        LSC_CallErrFunc("E0002: Not enough instance (LSC_Create)");
    } else {
        lsc->sj = sj;
        lsc->stat = LSC_STAT_STOP;
        lsc->bsize = SJ_GetNumData(sj, SJ_LIN_FREE);
        lsc->bufmin = lsc->bsize * LSC_DEF_FLOW_TENTHS / 10;
        for (sinfo = lsc->sinfo; sinfo < lsc->sinfo + LSC_STM_MAX; sinfo++) {
            sinfo->stat = LSC_STM_STAT_WAIT;
        }
        lsc->used = TRUE;
    }
    LSC_UnlockCrs(&mask);
    return lsc;
}

void LSC_Destroy(LSC lsc)
{
    Sint32 mask;

    if (lsc == NULL) {
        return;
    }
    LSC_LockCrs(&mask);
    LSC_Stop(lsc);
    lsc->used = FALSE;
    memset(lsc, 0, sizeof(LSC_OBJ));
    LSC_UnlockCrs(&mask);
}

/* @bug it changes the queue without LSC_LockCrs, unlike LSC_Start and
 * LSC_Stop. a server pass that interrupts it can lose a change to the
 * queue */
Sint32 LSC_EntryFname(LSC lsc, char *fname)
{
    Sint32 pos;
    Sint32 prev;
    Sint32 sid;
    LSC_SINFO *sinfo;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return -1;
    }
    if (fname == NULL) {
        LSC_CallErrFunc("E0011: Illigal parameter fname=%s", fname);
        return -1;
    }
    if (lsc->nstm >= LSC_STM_MAX) {
        return -1;
    }
    pos = (lsc->wpos + LSC_STM_MAX - 1) % LSC_STM_MAX;
    prev = lsc->sinfo[pos].sid;
    if (prev == SID_MAX) {
        sid = 0;
    } else {
        sid = prev + 1;
    }
    sinfo = &lsc->sinfo[lsc->wpos];
    sinfo->sid = sid;
    strncpy(sinfo->fname, fname, LSC_FNAME_MAX);
    sinfo->stat = LSC_STM_STAT_WAIT;
    sinfo->rdsct = 0;
    lsc->nstm++;
    lsc->wpos = (lsc->wpos + 1) % LSC_STM_MAX;
    if (lsc->stat == LSC_STAT_WAIT) {
        lsc->stat = LSC_STAT_EXEC;
    }
    return sid;
}

void LSC_Start(LSC lsc)
{
    Sint32 mask;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return;
    }
    LSC_LockCrs(&mask);
    if (lsc->stat != LSC_STAT_STOP) {
        LSC_Stop(lsc);
    }
    if (lsc->nstm > 0) {
        lsc->stat = LSC_STAT_EXEC;
    } else {
        lsc->stat = LSC_STAT_WAIT;
    }
    LSC_UnlockCrs(&mask);
}

void LSC_Stop(LSC lsc)
{
    Sint32 mask;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return;
    }
    LSC_LockCrs(&mask);
    if (lsc == NULL) {
        return;
    }
    if (lsc->fp != NULL) {
        /* @bug a read in flight holds lsc->ck off the joint's free line, and
         * the stop doesn't put it back, as lsc_StatRead's failed read
         * doesn't */
        if (lsc->rdflg == TRUE) {
            LSC_FsStopRd(lsc->fp);
            lsc->rdflg = FALSE;
        }
        LSC_FsClose(lsc->fp);
        lsc->fp = NULL;
    }
    lsc->fsct = 0;
    lsc->wpos = 0;
    lsc->rpos = 0;
    lsc->nstm = 0;
    lsc->stat = LSC_STAT_STOP;
    LSC_UnlockCrs(&mask);
}

void LSC_Pause(LSC lsc, Sint32 sw)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return;
    }
    lsc->pause = (sw == TRUE);
}

void LSC_ExecServer(void)
{
    Sint32 mask;
    Sint32 i;

    LSC_LockCrs(&mask);
    for (i = 0; i < LSC_OBJ_MAX; i++) {
        if (lsc_obj[i].used == TRUE) {
            lsc_ExecHndl(&lsc_obj[i]);
        }
    }
    LSC_UnlockCrs(&mask);
}

Sint32 LSC_GetStat(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return -1;
    }
    return lsc->stat;
}

Sint32 LSC_GetNumStm(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return -1;
    }
    return lsc->nstm;
}

Sint32 LSC_GetStmId(LSC lsc, Sint32 no)
{
    Sint32 pos;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return -1;
    }
    if (no < 0 || no >= lsc->nstm) {
        LSC_CallErrFunc("E0009: Illigal parameter no=%d", no);
        return -1;
    }
    pos = (lsc->rpos + no) % LSC_STM_MAX;
    return lsc->sinfo[pos].sid;
}

char *LSC_GetStmFname(LSC lsc, Sint32 sid)
{
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return NULL;
    }
    for (i = 0; i < LSC_STM_MAX; i++) {
        if (lsc->sinfo[i].sid == sid) {
            break;
        }
    }
    if (i == LSC_STM_MAX) {
        LSC_CallErrFunc("E0012: Can not find stream ID =%d", sid);
        return NULL;
    }
    return lsc->sinfo[i].fname;
}

Sint32 LSC_GetStmStat(LSC lsc, Sint32 sid)
{
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return -1;
    }
    for (i = 0; i < LSC_STM_MAX; i++) {
        if (lsc->sinfo[i].sid == sid) {
            break;
        }
    }
    if (i == LSC_STM_MAX) {
        LSC_CallErrFunc("E0012: Can not find stream ID =%d", sid);
        return -1;
    }
    return lsc->sinfo[i].stat;
}

Sint32 LSC_GetStmRdSct(LSC lsc, Sint32 sid)
{
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return 0;
    }
    for (i = 0; i < LSC_STM_MAX; i++) {
        if (lsc->sinfo[i].sid == sid) {
            break;
        }
    }
    if (i == LSC_STM_MAX) {
        LSC_CallErrFunc("E0012: Can not find stream ID =%d", sid);
        return 0;
    }
    return lsc->sinfo[i].rdsct;
}

void LSC_SetFlowLimit(LSC lsc, Sint32 min)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return;
    }
    if (min < 0 || min > lsc->bsize) {
        LSC_CallErrFunc("E0010: Illigal parameter min=%d", min);
        return;
    }
    lsc->bufmin = min;
}

Sint32 LSC_GetFlowLimit(LSC lsc)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return -1;
    }
    return lsc->bufmin;
}

void LSC_EntryChgStatFunc(LSC_STATFN func, void *obj1, void *obj2)
{
    if (func == NULL) {
        lsc_stat_func = NULL;
        lsc_stat_obj1 = NULL;
        lsc_stat_obj2 = NULL;
        return;
    }
    lsc_stat_func = func;
    lsc_stat_obj1 = obj1;
    lsc_stat_obj2 = obj2;
}

void LSC_CallStatFunc(void)
{
    if (lsc_stat_func != NULL) {
        lsc_stat_func(lsc_stat_obj1, lsc_stat_obj2);
    }
}

void LSC_SetLpFlg(LSC lsc, Sint32 sw)
{
    if (lsc == NULL) {
        LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
        return;
    }
    lsc->lpflg = sw;
}
