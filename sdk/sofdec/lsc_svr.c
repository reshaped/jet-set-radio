/* LSC's server. it reads each queued file's sectors straight into free chunks
 * of the handle's joint */
#include <cri_lsc.h>
/* only the port declares LSC_CallErrFunc here. the original calls it
 * undeclared, so SHC passes each call's arguments in registers. the variadic
 * prototype would put the arguments after format on the stack */
#ifdef NONMATCHING
#include <lsc_err.h>
#endif
#include <lsc_fs.h>
#include <lsc_svr.h>
#include <sg_xpt.h>
#include <string.h>

#define LSC_SCT_SIZE 2048

/* the name lsc_StatEnd enters again when a looping handle's file ends. it is
 * held outside the queue while the status callback runs. every handle shares
 * it */
static char lsc_loop_fname[LSC_FNAME_MAX];

/* request a read of whole sectors into a free chunk of the joint. lsc->ck
 * holds the chunk while the read runs, so rdflg must be FALSE. lsc_StatRead
 * puts the part the read didn't fill back on the free line */
void lsc_Request(LSC lsc)
{
    Sint32 nfree;
    Sint32 nsct;
    SJCK ck;

    nfree = SJ_GetNumData(lsc->sj, SJ_LIN_FREE);
    if (lsc->bsize - nfree > lsc->bufmin) {
        return;
    }
    SJ_GetChunk(lsc->sj, SJ_LIN_FREE, nfree, &ck);
    nsct = ck.len / LSC_SCT_SIZE;
    if (nsct <= 0) {
        SJ_UngetChunk(lsc->sj, SJ_LIN_FREE, &ck);
        return;
    }
    lsc->reqsct = gdFsReqRd32(lsc->fp, nsct, ck.data);
    if (lsc->reqsct <= 0) {
        SJ_UngetChunk(lsc->sj, SJ_LIN_FREE, &ck);
        return;
    }
    lsc->ck = ck;
    lsc->rdflg = TRUE;
}

void lsc_StatWait(LSC lsc)
{
    LSC_SINFO *sinfo;
    Sint32 nsct;

    sinfo = &lsc->sinfo[lsc->rpos];
    if (lsc->nstm > 0) {
        if (lsc->fp == NULL) {
            /* @bug a file that won't open leaves fp null, and the pass
             * carries on. after E0005, fsct takes nsct, which nothing set, and
             * the file becomes LSC_STM_STAT_READ. each later pass reports
             * E0007, and the queue never moves past the file. the port
             * returns instead, so the next pass tries the open again */
            if ((lsc->fp = LSC_FsOpen(sinfo->fname, NULL)) == NULL) {
                /* @bug LSC_CallErrFunc reads the arguments after format from
                 * the stack, where this call, E0005's and E0006's don't put
                 * them. each message takes a stack word the call never wrote
                 * in place of the name, nstm or fp */
                LSC_CallErrFunc("E0004: Can not open '%s'", sinfo->fname);
#ifdef NONMATCHING
                return;
#endif
            }
            if (!LSC_FsGetFileSctSize(lsc->fp, &nsct)) {
                LSC_CallErrFunc("E0005: Can not get file size '%s'",
                                sinfo->fname);
#ifdef NONMATCHING
                LSC_FsClose(lsc->fp);
                lsc->fp = NULL;
                return;
#endif
            }
            lsc->fsct = nsct;
            sinfo->rdsct = 0;
        }
        if (lsc->rdflg == FALSE) {
            lsc_Request(lsc);
        }
        sinfo->stat = LSC_STM_STAT_READ;
    } else if (lsc->fp != NULL) {
        LSC_CallErrFunc("E0006: Illigal member nstm='%d' fp='%08x'h", lsc->nstm,
                        lsc->fp);
    }
}

void lsc_StatRead(LSC lsc)
{
    LSC_SINFO *sinfo;
    Sint32 stat;
    Sint32 bytes;
    SJCK ck, rest;

    if (lsc->fp == NULL) {
        LSC_CallErrFunc("E0007: lsc->fp=NULL");
        return;
    }
    if (lsc->rdflg == TRUE) {
        sinfo = &lsc->sinfo[lsc->rpos];
        stat = LSC_FsGetStat(lsc->fp);
        if (stat == GDD_STAT_COMPLETE) {
            bytes = LSC_FsGetNumRd(lsc->fp);
            ck = lsc->ck;
            SJ_SplitChunk(&ck, bytes, &ck, &rest);
            SJ_PutChunk(lsc->sj, SJ_LIN_DATA, &ck);
            SJ_UngetChunk(lsc->sj, SJ_LIN_FREE, &rest);
            sinfo->rdsct += bytes / LSC_SCT_SIZE;
            if (sinfo->rdsct >= lsc->fsct) {
                sinfo->stat = LSC_STM_STAT_END;
            }
            lsc->rdflg = FALSE;
        } else if (stat == GDD_STAT_ERR) {
            /* @bug a failed read never returns its chunk to the joint. the
             * pass then goes on to lsc_Request, though the handle is now
             * LSC_STAT_ERR */
            LSC_CallErrFunc("E0008: GDFS error (lsc_StatRead)");
            lsc->stat = LSC_STAT_ERR;
            lsc->rdflg = FALSE;
        }
    }
    if (lsc->rdflg == FALSE) {
        lsc_Request(lsc);
    }
}

void lsc_StatEnd(LSC lsc)
{
    if (lsc->fp == NULL) {
        return;
    }
    LSC_FsClose(lsc->fp);
    lsc->fp = NULL;
    if (lsc->lpflg == TRUE) {
        /* @bug the copy keeps LSC_FNAME_MAX - 1 bytes. the queue keeps a
         * name of LSC_FNAME_MAX bytes or more unterminated, so its first open
         * reads past it. the name entered again is cut one byte short, and
         * lsc_loop_fname's last byte, which nothing writes, terminates it */
        memcpy(lsc_loop_fname, lsc->sinfo[lsc->rpos].fname, LSC_FNAME_MAX - 1);
    }
    lsc->nstm--;
    lsc->rpos = (lsc->rpos + 1) % LSC_STM_MAX;
    if (lsc->nstm <= 0) {
        LSC_CallStatFunc();
        lsc->stat = LSC_STAT_WAIT;
    }
    if (lsc->lpflg == TRUE) {
        LSC_EntryFname(lsc, lsc_loop_fname);
    }
}

void lsc_ExecHndl(LSC lsc)
{
    if (lsc->pause == TRUE || lsc->stat != LSC_STAT_EXEC || lsc->nstm <= 0) {
        return;
    }
    if (lsc->sinfo[lsc->rpos].stat == LSC_STM_STAT_READ) {
        lsc_StatRead(lsc);
    }
    if (lsc->sinfo[lsc->rpos].stat == LSC_STM_STAT_END) {
        lsc_StatEnd(lsc);
    }
    if (lsc->sinfo[lsc->rpos].stat == LSC_STM_STAT_WAIT) {
        lsc_StatWait(lsc);
    }
}
