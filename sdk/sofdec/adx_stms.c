/* ADX disc streams. each reads a GD-ROM file, or a run of sectors, into a
 * stream joint. it reads only in ADXSTM_ExecServer, one request at a time */
#include <sg_xpt.h>
#include <shinobi.h>
#include <sj.h>
#include <sofdec.h>
#include <string.h>

#define ADXSTM_MAX_OBJ 32
#define ADXSTM_SCT_SIZE 2048
/* maxsct until ADXSTM_SetReqRdSize sets it: no limit */
#define ADXSTM_MAX_SCT 0x7fffffff

typedef struct {
    Sint8 used;
    Sint8 stat;
    Sint8 rqst; /* 1 while a read is in progress */
    SJ sj;
    GDFS gdfs;
    Sint32 stsct; /* the read position, in sectors, when ADXSTM_Start ran */
    /* the stream's first sector in gdfs. every other sector position here,
     * eossct's and ADXSTM_Tell's among them, counts from it */
    Sint32 ofst;
    Sint32 fsize; /* the stream's size, in bytes */
    Sint32 rdsize; /* bytes a read asks of the joint's free line */
    /* a pass asks for a read while sj holds fewer bytes of data than this */
    Sint32 bufsize;
    Sint32 rdsct; /* sectors of the read in progress */
    SJCK ck; /* the chunk the read fills */
    Sint32 maxsct; /* the most sectors a read asks for */
    Sint32 eossct; /* the sector reads stop at: the stream's end by default */
    Sint32 rdbyte; /* bytes read since ADXSTM_Start */
    /* called with eosobj when a read ends at eossct */
    void (*eosfunc)(void *obj);
    void *eosobj;
    char fname[32];
    Sint32 unk_60;
} ADXSTM_OBJ;

/* the ticks of timer 0 that the last gdFsStopRd of ADXSTM_Stop took */
Sint32 adxstm_stoprd_time = 0;
/* the passes that found a stream with no joint, or a joint with no function
 * table */
Sint32 adxstm_sj_internal_error_cnt = 0;
ADXSTM_OBJ adxstmf_obj[ADXSTM_MAX_OBJ];

Sint32 ADXSTM_Init(void)
{
    memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
    return 1;
}

void ADXSTM_Reset(void)
{
}

void ADXSTM_Finish(void)
{
}

/* make a stopped stream of the fsize bytes of gdfs from its sector ofst, into
 * sj. bufsize and rdsize start as the bytes free in sj. it returns null when
 * all ADXSTM_MAX_OBJ streams are in use */
ADXSTM_OBJ *ADXSTMF_Create(GDFS gdfs, Sint32 ofst, Sint32 fsize, SJ sj)
{
    Sint32 i;
    ADXSTM_OBJ *stm;

    for (i = 0; i < ADXSTM_MAX_OBJ; i++) {
        if (adxstmf_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXSTM_MAX_OBJ) {
        return NULL;
    }
    stm = &adxstmf_obj[i];
    stm->stat = ADXSTM_STAT_STOP;
    stm->rqst = 0;
    stm->sj = sj;
    stm->gdfs = gdfs;
    stm->stsct = 0;
    stm->ofst = ofst;
    stm->fsize = fsize;
    stm->maxsct = ADXSTM_MAX_SCT;
    stm->eossct = (stm->fsize + ADXSTM_SCT_SIZE - 1) / ADXSTM_SCT_SIZE;
    stm->used = 1;
    stm->bufsize = stm->rdsize = sj->vtbl->GetNumData(sj, SJ_LIN_FREE);
    return stm;
}

void ADXSTMF_Destroy(ADXSTM_OBJ *stm)
{
    memset(stm, 0, sizeof(ADXSTM_OBJ));
}

ADXSTM ADXSTM_OpenFname(char *fname, SJ sj)
{
    GDFS gdfs;
    Sint32 fsize;
    ADXSTM_OBJ *stm;

    if ((gdfs = gdFsOpen(fname, NULL)) == NULL) {
        ADXERR_CallErrFunc("E8101210: can't open '%s' (ADXSTM_OpenFname)",
                           fname);
        return NULL;
    }
    if (gdFsGetFileSize(gdfs, &fsize) == FALSE) {
        ADXERR_CallErrFunc("E8101211: can't GetFileSize (ADXSTM_OpenFname)");
        gdFsClose(gdfs);
        return NULL;
    }
    /* @bug when no stream is free, gdfs stays open */
    stm = ADXSTMF_Create(gdfs, 0, fsize, sj);
    if (stm != NULL) {
        strncpy(stm->fname, fname, sizeof(stm->fname));
    }
    return stm;
}

ADXSTM ADXSTM_OpenRange(Sint32 fad, Sint32 nsct, SJ sj)
{
    GDFS gdfs;
    ADXSTM_OBJ *stm;

    if ((gdfs = gdFsOpenRange(fad, nsct)) == NULL) {
        ADXERR_CallErrFunc(
            "E8101212: can't open fad=%d, nsct=%d (ADXSTM_OpenRange)", fad,
            nsct);
        return NULL;
    }
    /* @bug when no stream is free, gdfs stays open */
    stm = ADXSTMF_Create(gdfs, 0, nsct * ADXSTM_SCT_SIZE, sj);
    if (stm != NULL) {
        strncpy(stm->fname, "OpenRange", sizeof(stm->fname));
    }
    return stm;
}

/* a stream of the nsct sectors of fname from its sector ofst */
ADXSTM ADXSTM_OpenFileRange(char *fname, Sint32 ofst, Sint32 nsct, SJ sj)
{
    GDFS gdfs;
    ADXSTM_OBJ *stm;

    if ((gdfs = gdFsOpen(fname, NULL)) == NULL) {
        /* @bug the message names ADXSTM_OpenFnameRange */
        ADXERR_CallErrFunc("E8101213: can't open '%s'(ADXSTM_OpenFnameRange)",
                           fname);
        return NULL;
    }
    /* @bug when no stream is free, gdfs stays open */
    stm = ADXSTMF_Create(gdfs, ofst, nsct * ADXSTM_SCT_SIZE, sj);
    if (stm != NULL) {
        strncpy(stm->fname, fname, sizeof(stm->fname));
        ADXSTM_Seek(stm, 0);
    }
    return stm;
}

void ADXSTM_Close(ADXSTM stm)
{
    ADXSTM_OBJ *obj = stm;

    if (obj != NULL) {
        ADXSTM_Stop(stm);
        if (obj->gdfs != NULL) {
            gdFsClose(obj->gdfs);
        }
        ADXSTMF_Destroy(obj);
    }
}

Sint32 ADXSTM_Tell(ADXSTM stm);

Sint32 ADXSTM_Start(ADXSTM stm)
{
    ADXSTM_OBJ *obj = stm;

    if (obj->fsize == 0) {
        obj->rdbyte = 0;
        obj->stsct = 0;
        obj->stat = ADXSTM_STAT_READEND;
    } else {
        obj->stat = ADXSTM_STAT_READ;
        obj->rdbyte = 0;
        obj->stsct = ADXSTM_Tell(stm);
    }
    return 1;
}

void ADXSTM_Stop(ADXSTM stm)
{
    ADXSTM_OBJ *obj = stm;
    Sint32 t0;

    if (obj->rqst == 1 && obj->gdfs != NULL) {
        t0 = syTmrGetCount();
        gdFsStopRd(obj->gdfs);
        adxstm_stoprd_time = syTmrDiffCount(t0, syTmrGetCount());
        obj->rqst = 0;
    }
    obj->stat = ADXSTM_STAT_STOP;
}

Sint32 ADXSTM_Tell(ADXSTM stm)
{
    ADXSTM_OBJ *obj = stm;

    if (obj->gdfs != NULL) {
        return gdFsTell(obj->gdfs) - obj->ofst;
    }
    return 0;
}

Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 sct)
{
    ADXSTM_OBJ *obj = stm;
    Sint32 end = (obj->fsize + ADXSTM_SCT_SIZE - 1) / ADXSTM_SCT_SIZE;

    sct = (sct <= end) ? sct : end;
    gdFsSeek(obj->gdfs, obj->ofst + sct, GDD_SEEK_SET);
    return ADXSTM_Tell(stm);
}

void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *eosobj)
{
    ADXSTM_OBJ *obj = stm;

    obj->eosfunc = func;
    obj->eosobj = eosobj;
}

/* a negative eossct restores the default, the stream's end */
void ADXSTM_SetEos(ADXSTM stm, Sint32 eossct)
{
    ADXSTM_OBJ *obj = stm;

    if (eossct >= 0) {
        obj->eossct = eossct;
    } else {
        obj->eossct = (obj->fsize + ADXSTM_SCT_SIZE - 1) / ADXSTM_SCT_SIZE;
    }
}

void adxstm_sj_internal_error(void)
{
    adxstm_sj_internal_error_cnt++;
}

/* a pass of a reading stream. a read that ends puts its sectors on sj's data
 * line. it calls eosfunc if it ends at eossct. the stream becomes
 * ADXSTM_STAT_READEND once its reads reach its end. a failed read makes it
 * ADXSTM_STAT_ERROR, and so does the drive's GDD_ERR_TRAYOPEND or
 * GDD_ERR_UNITATTENT. a pass that requests no sectors, or whose request fails,
 * returns before it asks the drive */
void adxstmf_stat_exec(ADXSTM_OBJ *stm)
{
    SJ sj;
    Sint32 nbyte;
    Sint32 nsct;
    Sint32 stat;
    Sint32 cur;
    Sint32 end;
    Sint32 ndata;
    Sint32 left;
    Sint32 req;
    SJCK ck;
    SJCK rest;
    Sint32 eos;

    sj = stm->sj;
    if (stm->rqst == 1) {
        stat = gdFsGetStat(stm->gdfs);
        if (stat == GDD_STAT_COMPLETE) {
            nbyte = stm->rdsct * ADXSTM_SCT_SIZE;
            SJ_SplitChunk(&stm->ck, nbyte, &ck, &rest);
            sj->vtbl->PutChunk(sj, SJ_LIN_DATA, &ck);
            sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &rest);
            if (ADXSTM_Tell(stm) == stm->eossct && stm->eosfunc != NULL) {
                stm->eosfunc(stm->eosobj);
            }
            stm->rdbyte += nbyte;
            stm->rqst = 0;
            cur = ADXSTM_Tell(stm);
            end = (stm->fsize + ADXSTM_SCT_SIZE - 1) / ADXSTM_SCT_SIZE;
            if (cur >= end) {
                stm->stat = ADXSTM_STAT_READEND;
            }
        } else if (stat == GDD_STAT_ERR) {
            stm->stat = ADXSTM_STAT_ERROR;
            stm->rqst = 0;
        }
    }
    if (stm->rqst == 0) {
        if (sj == NULL || sj->vtbl == NULL) {
            adxstm_sj_internal_error();
            goto check_drive;
        }
        ndata = sj->vtbl->GetNumData(sj, SJ_LIN_DATA);
        if (ndata < stm->bufsize) {
            sj->vtbl->GetChunk(sj, SJ_LIN_FREE, stm->rdsize, &stm->ck);
            nsct = stm->ck.len / ADXSTM_SCT_SIZE;
            eos = stm->eossct;
            cur = ADXSTM_Tell(stm);
            left = eos - cur;
            if (nsct < left) {
                req = nsct;
            } else {
                req = left;
            }
            req = (req < stm->maxsct) ? req : stm->maxsct;
            if (req == 0) {
                goto unget;
            }
            stm->rdsct = gdFsReqRd32(stm->gdfs, req, stm->ck.data);
            if (stm->rdsct <= 0) {
            unget:
                sj->vtbl->UngetChunk(sj, SJ_LIN_FREE, &stm->ck);
                return;
            } else {
                stm->rqst = 1;
            }
        }
    }
check_drive:
    stat = gdFsGetErrStat(stm->gdfs);
    if (stat == GDD_ERR_TRAYOPEND || stat == GDD_ERR_UNITATTENT) {
        stm->stat = ADXSTM_STAT_ERROR;
        stm->rqst = 0;
    }
}

void ADXSTMF_ExecHndl(ADXSTM_OBJ *stm)
{
    ADXCRS_Lock();
    if (stm->stat == ADXSTM_STAT_READ) {
        adxstmf_stat_exec(stm);
    }
    ADXCRS_Unlock();
}

void ADXSTM_ExecServer(void)
{
    Sint32 i;
    ADXSTM_OBJ *stm;

    for (i = 0; i < ADXSTM_MAX_OBJ; i++) {
        stm = &adxstmf_obj[i];
        if (stm->used == 1) {
            ADXSTMF_ExecHndl(stm);
        }
    }
}

Sint32 ADXSTM_GetStat(ADXSTM stm)
{
    ADXSTM_OBJ *obj = stm;

    return obj->stat;
}

Sint32 ADXSTM_GetCurOfst(ADXSTM stm, Sint32 *ofst)
{
    ADXSTM_OBJ *obj = stm;

    *ofst = ADXSTM_Tell(stm) - obj->stsct;
    return 1;
}

Sint32 ADXSTM_GetBufSize(ADXSTM stm, Sint32 *bufsize, Sint32 *rdsize)
{
    ADXSTM_OBJ *obj = stm;

    *bufsize = obj->bufsize;
    *rdsize = obj->rdsize;
    return 1;
}

SJ ADXSTM_GetSj(ADXSTM stm)
{
    ADXSTM_OBJ *obj = stm;

    return obj->sj;
}

Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 bufsize, Sint32 rdsize)
{
    ADXSTM_OBJ *obj = stm;

    obj->bufsize = bufsize;
    obj->rdsize = rdsize;
    return 1;
}

Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 maxsct)
{
    ADXSTM_OBJ *obj = stm;

    obj->maxsct = maxsct;
    return 1;
}

void ADXSTM_EntryErrFunc(void)
{
}

Sint32 ADXSTM_GetFsize(ADXSTM stm)
{
    ADXSTM_OBJ *obj = stm;

    return obj->fsize;
}

void ADXSTM_GetGdfsStat(ADXSTM stm, Sint32 *stat)
{
    ADXSTM_OBJ *obj = stm;

    *stat = gdFsGetStat(obj->gdfs);
}

Sint32 ADXSTM_GetFad(const char *fname, Sint32 *fad)
{
    GDFS_DIRINFO info;
    Sint32 ret;

    ret = gdFsGetDirInfo(fname, &info);
    *fad = info.fad;
    return ret;
}

Sint32 ADXSTM_GetFsizeSct(const char *fname, Sint32 *fsize)
{
    GDFS_DIRINFO info;
    Sint32 ret;

    ret = gdFsGetDirInfo(fname, &info);
    *fsize = (info.fsize + ADXSTM_SCT_SIZE - 1) / ADXSTM_SCT_SIZE;
    return ret;
}

Sint32 ADXSTM_GetFsizeByte(const char *fname, Sint32 *fsize)
{
    GDFS_DIRINFO info;
    Sint32 ret;

    ret = gdFsGetDirInfo(fname, &info);
    *fsize = info.fsize;
    return ret;
}
