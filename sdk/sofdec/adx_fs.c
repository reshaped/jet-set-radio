/* ADXF reads disc files by name, or AFS archives' members by partition and
 * ID. its positions and sizes count ADXF_SCT_SIZE-byte sectors. an AFS
 * header's offsets and sizes count bytes, as do ADXF_PTINFO's size,
 * fsize_byte and bsize */
#include "adx_fs.h"
#include <shinobi.h>
#include <string.h>

void ADXF_Ocbi(void *buf, Sint32 bsize);
const char *const adxf_build = "\nADXF Ver.5.55 Build:Sep 08 1999 21:25:47\n";

#define ADXF_ERR_OK 0
#define ADXF_PT_LOADED 0
#define ADXF_PT_ADDED 1
/* the bytes ADXF_LoadPartition clears at ptinfo: the table's header, then
 * the first file's offset and its size */
#define ADXF_PT_CLEAR_LEN 24
#define ADXF_DEF_DMA_ALIGN 32
#define ADXF_CMD_OPEN 1
#define ADXF_CMD_OPEN_AFS 2
#define ADXF_CMD_CLOSE 3
#define ADXF_CMD_READ_NW32 4
#define ADXF_CMD_STOP 5
#define ADXF_CMD_SEEK 6
#define ADXF_SCT_SIZE 2048
/* the most server passes adxf_LoadData makes while its request fails to
 * start, and again while it waits for the sectors */
#define ADXF_RETRY_MAX 10000
/* the failed sector reads in a row after which a partition's load gives up */
#define ADXF_LOAD_RETRY 3
/* an AFS archive's header, as Sint32s. word 0 is a mark the loaders don't
 * check. word AFS_NFILE is the file count. from AFS_FILES on, a pair of words
 * gives each file's offset from the archive's start and its size. both count
 * bytes */
#define AFS_NFILE 1
#define AFS_FILES 2
/* the most files an archive's header may list */
#define ADXF_AFS_FILE_MAX 0x10000
/* the passes of adxf_wait_1ms's empty loop */
#define ADXF_WAIT_PASSES 50000

/* a file's states, which adxf_ExecOne copies from its request's stream */
#define ADXF_STAT_STOP ADXSTM_STAT_STOP
#define ADXF_STAT_READING ADXSTM_STAT_READ
#define ADXF_STAT_READEND ADXSTM_STAT_READEND
#define ADXF_STAT_ERROR ADXSTM_STAT_ERROR

/* the errors. ADXF_ERR_FATAL is a file that can't be found, opened or read.
 * it is also a read that can't start, or a stop with no read to stop.
 * ADXF_ERR_INTERNAL is a joint SJRBF_Create can't make. ADXF_ERR_PRM is a
 * bad parameter. ADXF_ERR_AFS_FILE is an archive that lists over
 * ADXF_AFS_FILE_MAX files */
#define ADXF_ERR_FATAL (-1)
#define ADXF_ERR_INTERNAL (-2)
#define ADXF_ERR_PRM (-3)
#define ADXF_ERR_AFS_FILE (-4)

/* ADXF_Seek's origins: the file's start, the read position and the file's
 * end */
#define ADXF_SEEK_SET 0
#define ADXF_SEEK_CUR 1
#define ADXF_SEEK_END 2

/* an added archive's entry for a file its header gives a nonzero offset */
typedef struct adxf_entry {
    Uint16 fno;
    Uint16 fsize; /* in sectors */
    Sint32 ofst; /* in sectors from the archive's first */
} ADXF_ENTRY;

/* the sector buffers of ADXF_LoadPartition and ADXF_AddPartition. each is
 * used from its first ADXF_DEF_DMA_ALIGN boundary past its start. their
 * lengths count Sint32s where bytes would do, so each is four times the size
 * it needs */
static Sint32 adxf_load_buf[ADXF_SCT_SIZE + ADXF_DEF_DMA_ALIGN];
static Sint32 adxf_add_buf[ADXF_SCT_SIZE + ADXF_DEF_DMA_ALIGN];

ADXF ADXF_Open(char *fname, void *atr);
void ADXF_Close(ADXF adxf);
Sint32 ADXF_ReadNw32(ADXF adxf, Sint32 nsct, void *buf);
Sint32 ADXF_Stop(ADXF adxf);
Sint32 ADXF_GetNumReadSct(ADXF adxf);
Sint32 ADXF_GetStat(ADXF adxf);

#define HSTRY_ENTRY 0
#define HSTRY_EXIT 1
#define HSTRY_NO_PRM (-1)

/* record a command's entry or exit, with its parameters, in the ring
 * adxf_cmd_hstry. an entry first counts the call in adxf_cmd_ncall */
void adxf_SetCmdHstry(Sint32 cmdid, Sint32 fg, Sint32 prm1, Sint32 prm2,
                      Sint32 prm3)
{
    ADXF_CMD_HSTRY *hstry;

    adxf_hstry_no %= ADXF_CMD_HSTRY_MAX;
    hstry = &adxf_cmd_hstry[adxf_hstry_no];
    if (fg == HSTRY_ENTRY) {
        adxf_cmd_ncall[cmdid]++;
    }
    hstry->cmdid = cmdid;
    hstry->fg = fg;
    hstry->ncall = adxf_cmd_ncall[cmdid];
    hstry->prm[0] = prm1;
    hstry->prm[1] = prm2;
    hstry->prm[2] = prm3;
    adxf_hstry_no++;
}

void adxf_wait_1ms(void)
{
    Sint32 i;

    for (i = 0; i < ADXF_WAIT_PASSES; i++) {
#ifdef NONMATCHING
        /* keep the retry delay when GCC removes empty loops */
        __asm__ volatile("");
#endif
    }
}

Sint32 adxf_ChkPrmPt(Sint32 ptid, void *ptinfo)
{
    if (ptid < 0 || ptid >= ADXF_PART_MAX) {
        ADXERR_CallErrFunc(
            "E9040801:'ptid' is range outside.(adxf_ChkPrmPt)\n");
        return ADXF_ERR_PRM;
    }
    if (ptinfo == NULL) {
        ADXERR_CallErrFunc("E9040802:'ptinfo' is NULL.(adxf_ChkPrmPt)\n");
        return ADXF_ERR_PRM;
    }
    return ADXF_ERR_OK;
}

/* read nsct sectors of adxf into buf, running the servers itself. it returns
 * the sectors read, or 0 when the request doesn't start within ADXF_RETRY_MAX
 * passes. the original polls even a failed request for the full timeout */
Sint32 adxf_LoadData(ADXF adxf, Sint32 nsct, void *buf)
{
    Sint32 i;
    Sint32 n;

    for (i = 0; i < ADXF_RETRY_MAX; i++) {
        n = ADXF_ReadNw32(adxf, nsct, buf);
#ifdef NONMATCHING
        if (n < 0) {
            return 0;
        }
#endif
        if (n > 0) {
            break;
        }
        gdFsExecServer();
        ADXSTM_ExecServer();
        ADXF_ExecServer();
        adxf_wait_1ms();
    }
    if (i == ADXF_RETRY_MAX) {
        return 0;
    }
    for (i = 0; i < ADXF_RETRY_MAX; i++) {
        gdFsExecServer();
        ADXSTM_ExecServer();
        ADXF_ExecServer();
#ifdef NONMATCHING
        /* The server has closed a failed stream. Let the partition
         * loader retry this sector instead of polling a dead handle. */
        Sint32 status = ADXF_GetStat(adxf);
        if (status == ADXF_STAT_ERROR) {
            return 0;
        }
        if (status == ADXF_STAT_READEND) {
            break;
        }
#else
        if (ADXF_GetStat(adxf) == ADXF_STAT_READEND) {
            break;
        }
#endif
        adxf_wait_1ms();
    }
    return ADXF_GetNumReadSct(adxf);
}

#ifdef DREAMCAST
/* Disc builds already have the AFS directories. Resolve the base sector
 * from the mounted disc so the files can move when the GDI is rebuilt. */
static const struct {
    const char *name;
    Sint32 bytes, count;
    const Uint16 *sectors;
} archive_index[] = {
#include <partitions.inc>
    {0}};

static int load_index(Sint32 id, const char *name, ADXF_PTINFO *pt, Sint32 max)
{
    for (unsigned i = 0; archive_index[i].name; ++i) {
        if (strcmp(archive_index[i].name, name)) {
            continue;
        }
        GDFS_DIRINFO file;
        if (gdFsGetDirInfo(name, &file) < 0 ||
            file.fsize != archive_index[i].bytes) {
            return 0;
        }
        Sint32 count =
            archive_index[i].count < max ? archive_index[i].count : max;
        Sint32 bytes = (count + 1) * sizeof(Uint16);
        *pt = (ADXF_PTINFO){.size = sizeof *pt + ((bytes + 3) & ~3),
                            .top = file.fad,
                            .nfile = count,
                            .nentry = count,
                            .type = ADXF_PT_LOADED};
        memcpy(pt + 1, archive_index[i].sectors, bytes);
        adxf_ptinfo[id] = pt;
        return 1;
    }
    return 0;
}
#endif

Sint32 ADXF_LoadPartition(Sint32 ptid, char *fname, void *ptinfo, Sint32 nmax)
{
    Sint32 ret;
    Sint32 fad;
    ADXF adxf;
    Sint32 atr;
    ADXF_PTINFO *pt;
    Uint16 *first;
    Uint16 *fsize;
    Sint32 *buf;
    Sint32 file;
    Sint32 retry;
    Sint32 i;
    Sint32 nword;

    ret = adxf_ChkPrmPt(ptid, ptinfo);
    if (ret < 0) {
        return ret;
    }
#ifdef DREAMCAST
    if (nmax > 0 && load_index(ptid, fname, ptinfo, nmax)) {
        return ADXF_ERR_OK;
    }
#endif
    if (ADXSTM_GetFad(fname, &fad) < 0) {
        ADXERR_CallErrFunc(
            "E9040803:can't get FAD of '%s'.(ADXF_LoadPartition)\n", fname);
        return ADXF_ERR_FATAL;
    }
    if ((adxf = ADXF_Open(fname, &atr)) == NULL) {
        ADXERR_CallErrFunc("E9040804:can't open '%s'.(ADXF_LoadPartition)\n",
                           fname);
        return ADXF_ERR_FATAL;
    }
    ret = ADXF_ERR_FATAL;
    memset(ptinfo, 0, ADXF_PT_CLEAR_LEN);
    pt = adxf_ptinfo[ptid] = ptinfo;
    pt->next = NULL;
    pt->top = fad;
    pt->type = ADXF_PT_LOADED;
    first = (Uint16 *)((char *)pt + sizeof *pt);
    fsize = first + 1;
    buf = (Sint32 *)(((Uint32)adxf_load_buf + ADXF_DEF_DMA_ALIGN) &
                     ~(ADXF_DEF_DMA_ALIGN - 1));
    file = 0;
    pt->nfile = 0;
    for (retry = 0; retry < ADXF_LOAD_RETRY;) {
        if (adxf_LoadData(adxf, 1, buf) > 0) {
            if (pt->nfile == 0) {
                if (buf[AFS_NFILE] > ADXF_AFS_FILE_MAX) {
                    buf[AFS_NFILE] = ADXF_AFS_FILE_MAX;
                    ret = ADXF_ERR_AFS_FILE;
                    goto done;
                }
                pt->nfile = pt->nentry =
                    (nmax < buf[AFS_NFILE]) ? nmax : buf[AFS_NFILE];
                /* the header and its nfile + 1 Uint16s, rounded up to a
                 * multiple of 4. the sum is even, so adding 2 before the
                 * division rounds it up */
                pt->size = (sizeof(ADXF_PTINFO) +
                            ((pt->nfile + 1) * sizeof(Uint16)) + 2) /
                           4 * 4;
                *first = buf[AFS_FILES] / ADXF_SCT_SIZE;
                i = AFS_FILES + 1;
            } else {
                i = 1;
            }
            /* each file's pair of words starts at an even index. a sector
             * holds whole pairs, so its odd words are the sizes */
            nword = ADXF_SCT_SIZE / sizeof(Sint32);
            for (; i < nword; i += 2) {
                fsize[file++] = (buf[i] + ADXF_SCT_SIZE - 1) / ADXF_SCT_SIZE;
                if (file >= pt->nfile) {
                    ret = ADXF_ERR_OK;
                    goto done;
                }
            }
            retry = 0;
        } else {
            retry++;
        }
    }
    if (retry == ADXF_LOAD_RETRY) {
        ADXERR_CallErrFunc("E9040805:read error'%s'.(ADXF_LoadPartition)\n",
                           fname);
    }
done:
    if (ret == ADXF_ERR_AFS_FILE) {
        ADXERR_CallErrFunc("E9040806:'%s' is broken.(ADXF_LoadPartition)\n",
                           fname);
    }
    ADXF_Close(adxf);
    return ret;
}

/* overlay the AFS archive fname on partition ptid, which ADXF_LoadPartition
 * must have loaded. nmax and the archive's file count must be positive. the
 * lesser of the two becomes ptid's count. ptinfo needs room for an
 * ADXF_PTINFO, then an ADXF_ENTRY for each of those files with a nonzero
 * offset. each file ID under the count needs an overlay's entry or a size in
 * the loaded table. ptid keeps ptinfo once fname opens, even if a read then
 * fails. ptinfo's lifetime and the return values are as for
 * ADXF_LoadPartition.
 *
 * the loop takes file 0's pair before it checks the count. a count under 1
 * still writes file 0's entry. ADXF_GetFileRange bounds a file ID only by the
 * top table's count. it reads the loaded table's size for any ID no overlay
 * holds */
Sint32 ADXF_AddPartition(Sint32 ptid, char *fname, void *ptinfo, Sint32 nmax)
{
    ADXF_PTINFO *pt = ptinfo;
    Sint32 ret;
    Sint32 fad;
    ADXF adxf;
    Sint32 atr;
    ADXF_ENTRY *files;
    ADXF_ENTRY *entry;
    Sint32 *buf;
    Sint32 file;
    Sint32 nentry;
    Sint32 retry;
    Sint32 i;
    Sint32 nword;

    ret = adxf_ChkPrmPt(ptid, ptinfo);
    if (ret < 0) {
        return ret;
    }
    if (ADXSTM_GetFad(fname, &fad) < 0) {
        ADXERR_CallErrFunc("E9040807:can't find '%s'.(ADXF_AddPartition)\n",
                           fname);
        return ADXF_ERR_FATAL;
    }
    if ((adxf = ADXF_Open(fname, &atr)) == NULL) {
        ADXERR_CallErrFunc("E9040808:cannot open '%s'.(ADXF_AddPartition)\n",
                           fname);
        return ADXF_ERR_FATAL;
    }
    pt->next = adxf_ptinfo[ptid];
    ret = ADXF_ERR_FATAL;
    adxf_ptinfo[ptid] = ptinfo;
    pt->top = fad;
    pt->type = ADXF_PT_ADDED;
    files = (ADXF_ENTRY *)((char *)pt + sizeof *pt);
    buf = (Sint32 *)(((Uint32)adxf_add_buf + ADXF_DEF_DMA_ALIGN) &
                     ~(ADXF_DEF_DMA_ALIGN - 1));
    file = 0;
    nentry = 0;
    pt->nfile = 0;
    for (retry = 0; retry < ADXF_LOAD_RETRY;) {
        if (adxf_LoadData(adxf, 1, buf) > 0) {
            i = 0;
            if (pt->nfile == 0) {
                if (buf[AFS_NFILE] > ADXF_AFS_FILE_MAX) {
                    buf[AFS_NFILE] = ADXF_AFS_FILE_MAX;
                    ret = ADXF_ERR_AFS_FILE;
                    goto done;
                }
                pt->nfile = (nmax < buf[AFS_NFILE]) ? nmax : buf[AFS_NFILE];
                i = AFS_FILES;
            }
            nword = ADXF_SCT_SIZE / sizeof(Sint32);
            while (i < nword) {
                if (buf[i] == 0) {
                    i += 2;
                } else {
                    entry = &files[nentry++];
                    entry->fno = file;
                    entry->ofst =
                        (buf[i++] + ADXF_SCT_SIZE - 1) / ADXF_SCT_SIZE;
                    entry->fsize =
                        (buf[i++] + ADXF_SCT_SIZE - 1) / ADXF_SCT_SIZE;
                }
                file++;
                if (file >= pt->nfile) {
                    ret = ADXF_ERR_OK;
                    goto done;
                }
            }
            retry = 0;
        } else {
            retry++;
        }
    }
    if (retry == ADXF_LOAD_RETRY) {
        /* @bug this message and E9040810's name ADXF_LoadPartition */
        ADXERR_CallErrFunc("E9040809:read error'%s'.(ADXF_LoadPartition)\n",
                           fname);
    }
done:
    if (ret == ADXF_ERR_AFS_FILE) {
        ADXERR_CallErrFunc("E9040810:'%s' is broken.(ADXF_LoadPartition)\n",
                           fname);
    }
    pt->nentry = nentry;
    pt->size = pt->next->size + (pt->nentry * sizeof(ADXF_ENTRY)) +
               sizeof(ADXF_PTINFO);
    ADXF_Close(adxf);
    return ret;
}

/* the bytes of ptid's tables: the loaded archive's and each added one's. ptid
 * must name a loaded partition */
Sint32 ADXF_GetPtinfoSize(Sint32 ptid)
{
    ADXF_PTINFO *pt;

    pt = adxf_ptinfo[ptid];
    return pt->size;
}

ADXF adxf_AllocAdxFs(void)
{
    ADXF adxf;
    Sint32 i;

    adxf = NULL;
    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        if (adxf_obj[i].used == 0) {
            adxf = &adxf_obj[i];
            break;
        }
    }
    return adxf;
}

ADXF adxf_CreateAdxFs(void)
{
    ADXF adxf;

    adxf = adxf_AllocAdxFs();
    if (adxf == NULL) {
        return NULL;
    }
    adxf->stat = ADXF_STAT_STOP;
    adxf->stm = NULL;
    adxf->rdstpos = 0;
    adxf->rqnsct = 0;
    adxf->rdnsct = 0;
    adxf->sjflag = 0;
    adxf->sj = NULL;
    adxf->used = 1;
    return adxf;
}

Sint32 adxf_SetFileInfo(ADXF adxf, char *fname)
{
    Sint32 ret;
    Sint32 fad;
    Sint32 fsize_sct;
    Sint32 fsize_byte;

    ret = ADXSTM_GetFad(fname, &fad);
    if (ret < 0) {
        ADXERR_CallErrFunc("E9040901:can't find '%s'.(ADXF_Open)\n", fname);
        return ret;
    }
    ret = ADXSTM_GetFsizeSct(fname, &fsize_sct);
    if (ret < 0) {
        ADXERR_CallErrFunc(
            "E9040902:can't get file size(sct) '%s'.(ADXF_Open)\n", fname);
        return ret;
    }
    ret = ADXSTM_GetFsizeByte(fname, &fsize_byte);
    if (ret < 0) {
        ADXERR_CallErrFunc(
            "E9040903:can't get file size(byte) '%s'.(ADXF_Open)\n", fname);
        return ret;
    }
    adxf->fad = fad;
    adxf->fsize_sct = fsize_sct;
    adxf->fsize_byte = fsize_byte;
    return ADXF_ERR_OK;
}

/* open the disc file fname, and return its handle. it returns null when all
 * ADXF_OBJ_MAX handles are open, or when ADXSTM can't give fname's frame
 * address and sizes. atr goes unread */
ADXF ADXF_Open(char *fname, void *atr)
{
    ADXF adxf;
    Sint32 ret;

    adxf_SetCmdHstry(ADXF_CMD_OPEN, HSTRY_ENTRY, (Sint32)fname, (Sint32)atr,
                     HSTRY_NO_PRM);
    ADXCRS_Lock();
    adxf = adxf_CreateAdxFs();
    if (adxf != NULL) {
        ret = adxf_SetFileInfo(adxf, fname);
        if (ret < 0) {
            ADXF_Close(adxf);
            adxf = NULL;
        }
    }
    ADXCRS_Unlock();
    adxf_SetCmdHstry(ADXF_CMD_OPEN, HSTRY_EXIT, (Sint32)fname, (Sint32)atr,
                     HSTRY_NO_PRM);
    return adxf;
}

Sint32 adxf_SetAfsFileInfo(ADXF adxf, Sint32 ptid, Sint32 flid)
{
    Sint32 ret;
    Sint32 ofst;
    Sint32 nsct;

    ret = ADXF_GetFileRange(ptid, flid, &ofst, &nsct);
    if (ret < 0) {
        return ADXF_ERR_PRM;
    }
    adxf->fad = ofst;
    adxf->fsize_sct = nsct;
    adxf->fsize_byte = (Sint32)((Uint32)nsct * ADXF_SCT_SIZE);
    return ADXF_ERR_OK;
}

/* open file flid of partition ptid, and return its handle. it returns null
 * when all ADXF_OBJ_MAX handles are open, or when ADXF_GetFileRange refuses
 * ptid or flid. the handle's byte size is its sectors' bytes, not the file's
 * own size */
ADXF ADXF_OpenAfs(Sint32 ptid, Sint32 flid)
{
    ADXF adxf;
    Sint32 ret;

    adxf_SetCmdHstry(ADXF_CMD_OPEN_AFS, HSTRY_ENTRY, ptid, flid, HSTRY_NO_PRM);
    ADXCRS_Lock();
    adxf = adxf_CreateAdxFs();
    if (adxf != NULL) {
        ret = adxf_SetAfsFileInfo(adxf, ptid, flid);
        if (ret < 0) {
            ADXF_Close(adxf);
            adxf = NULL;
        }
    }
    ADXCRS_Unlock();
    adxf_SetCmdHstry(ADXF_CMD_OPEN_AFS, HSTRY_EXIT, ptid, flid, HSTRY_NO_PRM);
    return adxf;
}

void adxf_CloseSjStm(ADXF adxf)
{
    if (adxf->stm != NULL) {
        ADXSTM_Close(adxf->stm);
        adxf->stm = NULL;
    }
    if (adxf->sj != NULL && adxf->sjflag == FALSE) {
        if (adxf_ocbi_fg == TRUE) {
            ADXF_Ocbi(adxf->buf, adxf->bsize);
        }
        SJ_Destroy(adxf->sj);
        adxf->sj = NULL;
    }
}

void ADXF_Close(ADXF adxf)
{
    adxf_SetCmdHstry(ADXF_CMD_CLOSE, HSTRY_ENTRY, (Sint32)adxf, HSTRY_NO_PRM,
                     HSTRY_NO_PRM);
    if (adxf == NULL) {
        return;
    }
    ADXCRS_Lock();
    if (adxf->stat == ADXF_STAT_READING) {
        ADXF_Stop(adxf);
    }
    memset(adxf, 0, sizeof(ADXF_OBJ));
    ADXCRS_Unlock();
    adxf_SetCmdHstry(ADXF_CMD_CLOSE, HSTRY_EXIT, (Sint32)adxf, HSTRY_NO_PRM,
                     HSTRY_NO_PRM);
}

void ADXF_CloseAll(void)
{
    Sint32 i;

    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        if (adxf_obj[i].used == TRUE) {
            ADXF_Close(&adxf_obj[i]);
        }
    }
}

Sint32 adxf_read_sj32(ADXF adxf, Sint32 nsct, SJ sj)
{
    ADXSTM stm;
    Sint32 rest;

    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040811:'adxf' is NULL.(adxf_read_sj32)\n");
        return ADXF_ERR_PRM;
    }
    if (nsct < 0) {
        ADXERR_CallErrFunc("E9040812:'nsct'is negative.(adxf_read_sj32)\n");
        return ADXF_ERR_PRM;
    }
    if (sj == NULL) {
        ADXERR_CallErrFunc("E9040813:'sj'is NULL.(adxf_read_sj32)\n");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        return 0;
    }
    if (adxf->stm != NULL) {
        ADXERR_CallErrFunc(
            "E9040815:'adxf->stm' isn't NULL.(adxf_read_sj32)\n");
        return ADXF_ERR_FATAL;
    }
    ADXCRS_Lock();
    adxf->rdstpos = (Sint32)((Uint32)adxf->fad + (Uint32)adxf->skpos);
    adxf->rqnsct =
        (nsct <
         (rest = (Sint32)((Uint32)adxf->fsize_sct - (Uint32)adxf->skpos)))
            ? nsct
            : rest;
    adxf->rdnsct = 0;
    stm = ADXSTM_OpenRange(adxf->rdstpos, adxf->rqnsct, sj);
    if (stm == NULL) {
        nsct = ADXF_ERR_FATAL;
    } else {
        adxf->stm = stm;
        adxf->stat = ADXF_STAT_READING;
        ADXSTM_Start(adxf->stm);
        nsct = adxf->rqnsct;
    }
    ADXCRS_Unlock();
    return nsct;
}

/* start reading nsct sectors from the read position into the caller's joint sj.
 * it returns as ADXF_ReadNw32 does. adxf must not be null: the call sets sjflag
 * even when adxf_read_sj32 refuses the request */
/* @bug called while an ADXF_ReadNw32 read runs, it returns 0 but still sets
 * sjflag. sjflag keeps that read's joint past the read's end. adxf->sj then
 * stays set. each later ADXF_ReadNw32 fails with E9040821 until ADXF_Close */
Sint32 ADXF_ReadSj32(ADXF adxf, Sint32 nsct, SJ sj)
{
    Sint32 n;

    ADXCRS_Lock();
    n = adxf_read_sj32(adxf, nsct, sj);
    adxf->sjflag = 1;
    ADXCRS_Unlock();
    return n;
}

/* start reading nsct sectors from the read position into buf, through a joint
 * the handle makes. buf must be aligned to ADXF_DEF_DMA_ALIGN bytes. it must
 * hold nsct * ADXF_SCT_SIZE bytes, even when fewer sectors are left. it returns
 * the sectors the read takes, 0 while another read runs, or an error */
Sint32 ADXF_ReadNw32(ADXF adxf, Sint32 nsct, void *buf)
{
    SJ sj;
    Sint32 ret;
    Uint32 addr;

    adxf_SetCmdHstry(ADXF_CMD_READ_NW32, HSTRY_ENTRY, (Sint32)adxf, nsct,
                     (Sint32)buf);
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040816:'adxf' is NULL.(ADXF_ReadNw32)\n");
        return ADXF_ERR_PRM;
    }
    if (nsct < 0) {
        ADXERR_CallErrFunc("E9040817:'nsct' is negative.(ADXF_ReadNw32)\n");
        return ADXF_ERR_PRM;
    }
    if (buf == NULL) {
        ADXERR_CallErrFunc("E9040818:'buf' is NULL.(ADXF_ReadNw32)\n");
        return ADXF_ERR_PRM;
    }
    addr = (Uint32)buf;
    if ((addr & (ADXF_DEF_DMA_ALIGN - 1)) != 0) {
        ADXERR_CallErrFunc(
            "E9040819:alignment of 'buf' isn't 32byte.(ADXF_ReadNw32)\n");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        return 0;
    }
    if (adxf->sj != NULL) {
        /* @bug the message reports a null 'sj' when the handle still holds
         * one */
        ADXERR_CallErrFunc("E9040821:'sj' is NULL.(ADXF_ReadNw32)\n");
        return ADXF_ERR_FATAL;
    }
    sj = SJRBF_Create(buf, nsct * ADXF_SCT_SIZE, 0);
    if (sj == NULL) {
        return ADXF_ERR_INTERNAL;
    }
    adxf->buf = buf;
    adxf->bsize = nsct * ADXF_SCT_SIZE;
    if (adxf_ocbi_fg == TRUE) {
        ADXF_Ocbi(adxf->buf, adxf->bsize);
    }
    ADXCRS_Lock();
    if ((ret = adxf_read_sj32(adxf, nsct, sj)) <= 0) {
        SJ_Destroy(sj);
    } else {
        adxf->sj = sj;
    }
    adxf->sjflag = FALSE;
    ADXCRS_Unlock();
    adxf_SetCmdHstry(ADXF_CMD_READ_NW32, HSTRY_EXIT, (Sint32)adxf, nsct,
                     (Sint32)buf);
    return ret;
}

Sint32 ADXF_Stop(ADXF adxf)
{
    Sint32 ofst;

    adxf_SetCmdHstry(ADXF_CMD_STOP, HSTRY_ENTRY, (Sint32)adxf, HSTRY_NO_PRM,
                     HSTRY_NO_PRM);
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040822:'adxf' is NULL.(ADXF_Stop)\n");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat != ADXF_STAT_STOP) {
        if (adxf->stat == ADXF_STAT_READEND) {
            adxf->stat = ADXF_STAT_STOP;
        } else {
            if (adxf->stm == NULL) {
                ADXERR_CallErrFunc(
                    "E9040823:'adxf->stm' is NULL.(ADXF_Stop)\n");
                return ADXF_ERR_FATAL;
            }
            ADXCRS_Lock();
            ADXSTM_Stop(adxf->stm);
            ADXSTM_GetCurOfst(adxf->stm, &ofst);
            adxf->rdnsct = ofst;
            adxf_CloseSjStm(adxf);
            adxf->stat = ADXF_STAT_STOP;
            ADXCRS_Unlock();
            adxf_SetCmdHstry(ADXF_CMD_STOP, HSTRY_EXIT, (Sint32)adxf,
                             HSTRY_NO_PRM, HSTRY_NO_PRM);
        }
    }
    return adxf->skpos;
}

void adxf_ExecOne(ADXF adxf)
{
    Sint32 ofst;

    if (adxf->stat != ADXF_STAT_READING) {
        return;
    }
    adxf->stat = ADXSTM_GetStat(adxf->stm);
    ADXSTM_GetCurOfst(adxf->stm, &ofst);
    adxf->rdnsct = ofst;
    if (adxf->stat == ADXF_STAT_READEND || adxf->stat == ADXF_STAT_ERROR) {
        adxf->skpos += adxf->rdnsct;
        adxf_CloseSjStm(adxf);
    }
}

void ADXF_ExecServer(void)
{
    Sint32 i;
    ADXF adxf;

    ADXCRS_Lock();
    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        adxf = &adxf_obj[i];
        if (adxf->used == 1) {
            adxf_ExecOne(adxf);
        }
    }
    ADXCRS_Unlock();
}

Sint32 ADXF_Seek(ADXF adxf, Sint32 pos, Sint32 type)
{
    adxf_SetCmdHstry(ADXF_CMD_SEEK, HSTRY_ENTRY, (Sint32)adxf, pos, type);
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040825:'adxf' is NULL.(ADXF_Seek)\n");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        ADXF_Stop(adxf);
    }
    if (type == ADXF_SEEK_SET) {
        adxf->skpos = pos;
    } else if (type == ADXF_SEEK_CUR) {
        adxf->skpos += pos;
    } else if (type == ADXF_SEEK_END) {
        adxf->skpos = adxf->fsize_sct + pos;
    } else {
        ADXERR_CallErrFunc("E9040826:'type' is illigal.(ADXF_Seek)\n");
        return ADXF_ERR_PRM;
    }
    if (adxf->skpos < 0) {
        adxf->skpos = 0;
    } else if (adxf->skpos > adxf->fsize_sct) {
        adxf->skpos = adxf->fsize_sct;
    }
    adxf_SetCmdHstry(ADXF_CMD_SEEK, HSTRY_EXIT, (Sint32)adxf, pos, type);
    return adxf->skpos;
}

Sint32 ADXF_Tell(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040827:'adxf' is NULL.(ADXF_Tell)\n");
        return ADXF_ERR_PRM;
    }
    return adxf->skpos;
}

Sint32 ADXF_GetFsizeSct(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040828:'adxf' is NULL.(ADXF_GetFsizeSct)\n");
        return ADXF_ERR_PRM;
    }
    return adxf->fsize_sct;
}

Sint32 ADXF_GetFsizeByte(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040829:'adxf' is NULL.(ADXF_GetFsizeByte)\n");
        return ADXF_ERR_PRM;
    }
    return adxf->fsize_byte;
}

/* start_fad must not be null, even when adxf is: *start_fad then gets 0 */
Sint32 ADXF_GetNumReqSct(ADXF adxf, Sint32 *start_fad)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040830:'adxf' is NULL.(ADXF_GetNumReqSct)\n");
        *start_fad = 0;
        return ADXF_ERR_PRM;
    }
    *start_fad = adxf->rdstpos;
    return adxf->rqnsct;
}

Sint32 ADXF_GetNumReadSct(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040831:'adxf' is NULL.(ADXF_GetNumReadSct)\n");
        return ADXF_ERR_PRM;
    }
    return adxf->rdnsct;
}

Sint32 ADXF_GetStat(ADXF adxf)
{
    if (adxf == NULL) {
        ADXERR_CallErrFunc("E9040832:'adxf' is NULL.(ADXF_GetStat)\n");
        return ADXF_ERR_PRM;
    }
    return adxf->stat;
}

/* @bug both messages reuse E9040828, ADXF_GetFsizeSct's code */
Sint32 adxf_ChkPrmGfr(Sint32 ptid, Sint32 flid)
{
    ADXF_PTINFO *pt;

    if (ptid < 0 || ptid >= ADXF_PART_MAX) {
        ADXERR_CallErrFunc(
            "E9040828:'ptid' is range outside.(ADXF_GetFileRange)\n");
        return ADXF_ERR_PRM;
    }
    pt = adxf_ptinfo[ptid];
    if (flid < 0 || flid >= pt->nfile) {
        ADXERR_CallErrFunc(
            "E9040828:'flid' is range outside.(ADXF_GetFileRange)\n");
        return ADXF_ERR_PRM;
    }
    return ADXF_ERR_OK;
}

Sint32 ADXF_GetFileRange(Sint32 ptid, Sint32 flid, Sint32 *fad, Sint32 *fnsct)
{
    Sint32 ret;
    ADXF_PTINFO *pt;
    ADXF_ENTRY *base;
    ADXF_ENTRY *entry;
    Uint16 *tbl;
    Uint16 *fsize;
    Sint32 top;
    Sint32 i;

    ret = adxf_ChkPrmGfr(ptid, flid);
    if (ret < 0) {
        *fad = -1;
        *fnsct = -1;
        goto end;
    }
    for (pt = adxf_ptinfo[ptid]; pt->next != NULL; pt = pt->next) {
        base = (ADXF_ENTRY *)((char *)pt + sizeof *pt);
        for (i = 0; i < pt->nentry; i++) {
            entry = &base[i];
            if (entry->fno == flid) {
                *fad = pt->top + entry->ofst;
                *fnsct = entry->fsize;
                goto end;
            }
        }
    }
    tbl = (Uint16 *)((char *)pt + sizeof *pt);
    top = *tbl;
    fsize = tbl + 1;
    for (i = 0; i < flid; i++) {
        top += fsize[i];
    }
    *fad = top + pt->top;
    *fnsct = fsize[flid];
end:
    return ret;
}

void ADXF_SetOcbiSw(Sint32 sw)
{
    adxf_ocbi_fg = sw;
}
