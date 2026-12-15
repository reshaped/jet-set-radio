/* the types and calls the GD file system's sources share */
#ifndef SHINOBI_GDFS_H
#define SHINOBI_GDFS_H
#include <sg_xpt.h>
#include <shinobi.h>
#include <gdfs_lif.h>

/* a sector's bytes, GDD_FS_SCTSIZE, as a shift */
#define SCT_SHIFT 11
/* the low bits a multiple of 32 has clear */
#define ALIGN32_MASK 31

typedef struct GDS_FS_HANDLE GDFS_HANDLE;
typedef struct GDS_FS_WORK GDFS_WORK;
typedef struct GDS_DCF GD_DCF;

/* a file handle, or the system handle, which carries the library's own
 * requests. a GDFS_ACT_DAPOS request keeps in fid the address its head
 * position's frame address goes to. a GDFS_ACT_SUBCODE request keeps in fad
 * the address of the GDFS_DAINFO it fills */
struct GDS_FS_HANDLE {
    GDFS_WORK *wk;
    Sint32 fid; /* the file's number in its directory, from 1, or 0 for none */
    Sint32 fad; /* the file's first frame address */
    Sint32 fsize; /* the file's size in bytes */
    Sint32 fsctsize; /* fsize in sectors, rounded up */
    Sint32 ofs; /* the next sector to read, counted from fad */
    Sint32 trnsed; /* bytes the request has transferred */
    Sint32 rsize; /* sectors the read requested */
    Sint32 trsize; /* bytes gdFsTrans32 requested */
    /* the read end, transfer end and error callbacks, each with the argument
     * it is passed first */
    GDFS_FUNC rdendcb;
    void *rdcb_1st;
    GDFS_FUNC trendcb;
    void *trcb_1st;
    GDFS_ERRFUNC errcb;
    void *errcb_1st;
    Sint32 gdchn; /* the request's number from the drive, 0 for none */
    /* the wait value get_cmd_stat last reported while the request was busy.
     * gdFsStopRd aborts a request only once it is 1 */
    volatile Sint32 gdchn_wait;
    Sint32 ex_errcode; /* the drive's extended error code for err */
    Sint16 act; /* the request type, a GDFS_ACT_ value */
    Sint16 trflag; /* the transfer state, a GDD_FS_TRANS_ value */
    Sint16 used; /* whether the handle is open */
    Sint16 tmode; /* the transfer mode, a GDD_FS_TMODE_ value */
    Sint16 stat; /* the request state, a GDD_STAT_ value or GDFS_STAT_FATAL */
    Sint16 err; /* the last failure's GDD_ERR_ code */
};

/* request types, in act */
#define GDFS_ACT_NONE 0
#define GDFS_ACT_READ 1
#define GDFS_ACT_SEEK 2
#define GDFS_ACT_STOP 3 /* a read being stopped */
#define GDFS_ACT_GDREAD 4 /* a read the drive holds for gdFsTrans32 */
#define GDFS_ACT_CMD 6
#define GDFS_ACT_SUBCODE 7 /* a subcode request, decoded into a GDFS_DAINFO */
#define GDFS_ACT_DAPOS 8 /* a CD-DA command, then a head position request */
#define GDFS_ACT_DRVSTAT 10

/* a directory entry as the library keeps it */
typedef struct GDS_FS_DIRREC_ENT {
    Sint32 sector; /* the first ISO 9660 sector, 150 below its frame address */
    Sint32 fsize; /* the entry's size in bytes */
    Uint8 flag; /* GDD_FF_ bits */
    Uint8 sid; /* the name's search ID, which a search compares first */
    Sint8 fname[GDD_FS_FNAMESIZE + 1];
    Sint8 pad[2];
} GDFS_DIRREC_ENT;

/* a directory as the library keeps it */
typedef struct GDS_FS_DIRREC_TBL {
    Sint32 dir_num; /* the entries it holds */
    Sint32 max_ent; /* the entries it has room for */
    Sint32 dir_fad; /* the frame address it was read from, 0 for none */
    Sint32 pad;
    GDFS_DIRREC_ENT dirrec_tbl[1]; /* max_ent entries, declared as one */
} GDFS_DIRREC_TBL;

/* indexes into get_cmd_stat's info. the bytes a busy or complete request has
 * transferred are at REQ_TRNSED. a failed request's GDD_ERR_ code is at
 * REQ_ERR, the word REQ_TRNSED names too. its extended error code is at
 * REQ_EX_ERRCODE. a busy request's wait value is at REQ_WAIT */
#define REQ_TRNSED 0
#define REQ_ERR 0
#define REQ_EX_ERRCODE 1
#define REQ_WAIT 2
/* indexes into get_drv_stat's info: the drive state and the disc type.
 * DISC_GDROM is a GD-ROM's type */
#define DRV_STAT 0
#define DRV_DISC 1
#define DISC_GDROM 0x80

/* the drive functions, gdctl.c's table, as gdFsGetGdDcf returns it. each
 * Sint32 member but trans, get_cmd_stat and check_trans issues a drive
 * command. such a member returns the request's number, or 0 when the drive
 * refuses the command */
struct GDS_DCF {
    Bool (*init_system)(void);
    /* for a tmode other than GDD_FS_TMODE_CPU and GDD_FS_TMODE_DMA, read
     * issues nothing and returns GDD_ERR_ILLTMODE */
    Sint32 (*read)(Sint32 fad, Sint32 nsct, void *buf, Sint32 tmode);
    Sint32 (*req_gd_read)(Sint32 fad, Sint32 nsct);
    /* start moving nbytes of the sectors request gdchn holds into buf by DMA.
     * it returns 0 once the DMA starts */
    Sint32 (*trans)(Sint32 gdchn, void *buf, Sint32 nbytes);
    /* request gdchn's state, a GDD_STAT_ value or one of the GDFS_STAT_ states
     * below. it fills info at the REQ_ indexes */
    Sint32 (*get_cmd_stat)(Sint32 gdchn, Sint32 *info);
    void (*read_abort)(Sint32 gdchn);
    Sint32 (*seek)(Sint32 fad);
    Sint32 (*init_drive)(void);
    /* it returns FALSE while the drive is busy. otherwise it returns TRUE,
     * with info filled at the DRV_ indexes */
    Bool (*get_drv_stat)(Sint32 *info);
    Sint32 (*check_trans)(Sint32 gdchn, Sint32 *size);
    Sint32 (*da_play)(Sint32 st_track, Sint32 end_track, Sint32 reptime);
    Sint32 (*da_play_sct)(Sint32 st_sct, Sint32 end_sct, Sint32 reptime);
    Sint32 (*da_pause)(void);
    Sint32 (*da_release)(Sint32 reptime);
    Sint32 (*get_toc)(Sint32 type, void *buf);
    Sint32 (*get_scd)(Sint32 type, Sint32 size, void *buf);
    Bool (*exec_server)(void);
    void (*reset)(void);
    /* request the drive state, and the track, frame address and index
     * under the head */
    Sint32 (*get_pos)(Sint32 *stat, Sint32 *track, Sint32 *fad, Sint32 *index);
    Sint32 (*get_ver)(char *ver);
};

/* the library's state, in the work area gdFsInitG takes. syshdl points to the
 * system handle, hndlist[0], and hndtbl to the max_open file handles that
 * follow it */
struct GDS_FS_WORK {
    Sint32 max_open;
    Sint32 pathtbl_fad; /* the path table's frame address */
    Sint32 pathtbl_size; /* the path table's size in bytes */
    const GD_DCF *dcf;
    GDFS_DIRREC curdir; /* the current directory */
    GDFS syshdl;
    GDFS hndtbl;
    volatile GDFS now_work; /* the handle whose request is running, or null */
    volatile Bool f_svr; /* set while gdFsGetStatG runs */
    /* the global error callback, and the argument it is passed first */
    GDFS_ERRFUNC g_errcb;
    void *g_errcb_1st;
    /* the drive's version, a digit to a byte: 1.10 is 0x10100. it stays 0
     * where the drive doesn't give it */
    Sint32 gdc_ver;
    Sint32 errstat; /* the global error, a GDD_ERR_ code */
    /* set once gdFsIsTrayOpenG finds the tray open, or a request fails with
     * GDD_ERR_TRAYOPEND or GDD_ERR_UNITATTENT. gdFsInitG clears it, and so
     * does gdFsReinitG */
    Bool istray;
    Sint16 f_init; /* set once the drive has started and the root has loaded */
    /* set while the library keeps a CD-DA play for gdFsDaReleaseG */
    Sint16 daplayed;
    /* the interface gdFsInitG was called through. gdFsWaitCompleteReq and
     * gdFsStopRd run the server through it */
    GDFS_LIF *liftbl;
    /* the buffer for the library's own reads, and for a subcode request's
     * data */
    Uint32 sctbuf[((GDD_FS_SCTSIZE * 2) + 64) / 4];
    GDFS_HANDLE hndlist[1];
};

/* the head position, from a frame's subcode Q channel, as gdDecSubcode
 * gives it. minute, second and frame are the time within the track */
struct subcode_position {
    Uint32 track;
    Uint32 minute;
    Uint32 second;
    Uint32 frame;
    /* the control byte in bits 24 to 31, above the absolute time in frames */
    Uint32 disc_frame;
    Uint32 index;
};

/* get_cmd_stat's states past the GDD_STAT_ values. the library treats FATAL as
 * GDD_STAT_ERR, though gdctl.c never returns it. gdFsGetStatG polls
 * check_trans on CONTINUE, and leaves the handle as it is on ABORTED.
 * shinobi.h's GDD_STAT_FATAL and GDD_STAT_CONTINUE have other values, and
 * nothing uses them */
#define GDFS_STAT_FATAL 64
#define GDFS_STAT_CONTINUE 65
#define GDFS_STAT_ABORTED 67

/* the library's work area, gdFsInitG's gdfs_work. it is null before gdFsInitG
 * takes one, and after gdFsFinishG */
extern GDFS_WORK *gd_wk;

/* the functions gdg_fs_lif_tbl holds. each has the contract of the gdFs call
 * it serves. each but gdFsInitG needs gd_wk set, and only gdFsReinitG checks
 * that it is */
Sint32 gdFsInitG(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                 void *dirbuf, GDFS_LIF *lif);
Sint32 gdFsReinitG(void);
void gdFsFinishG(void);
Sint32 gdFsSetGlobalErrG(Sint32 err);
Sint32 gdFsReadWG(Sint32 fad, Sint32 nsct, void *buf);
Sint32 gdFsLoadDirG(const char *dirname, GDFS_DIRREC gf_dirrec);
Sint32 gdFsLoadDirFastG(const char *dirname, GDFS_DIRREC gf_dirrec);
Sint32 gdFsSetDirG(GDFS_DIRREC gf_dirrec);
Sint32 gdFsGetDirInfoG(const char *name, GDFS_DIRINFO *dirinfo);
GDFS gdFsGetWorkHnG(void);
GDFS gdFsGetSysHnG(void);
GDFS gdFsCreateHnG(GDFS gdfs, Sint32 fid, Sint32 fad, Sint32 fsize);
GDFS gdFsOpenG(const char *fname, GDFS_DIRREC gf_dirrec);
GDFS gdFsOpenFastG(const char *fname, GDFS_DIRREC gf_dirrec);
GDFS gdFsOpenRangeG(Sint32 stsct, Sint32 nsct);
void gdFsExecServerG(void);
Sint32 gdFsGetGlobalErrG(void);
Sint32 gdFsGetTocG(Sint32 type, void *buf);
Sint32 gdFsGetDrvStatG(void);
Sint32 gdFsReqDrvStatG(void);
Sint32 gdFsDaPlayG(Sint32 st_track, Sint32 end_track, Sint32 reptime);
Sint32 gdFsDaPlaySctG(Sint32 st_sct, Sint32 end_sct, Sint32 reptime);
Sint32 gdFsDaStopG(void);
Sint32 gdFsDaPauseG(void);
Sint32 gdFsDaReleaseG(Sint32 reptime);
Sint32 gdFsDaGetInfoG(GDFS_DAINFO *dainfo);
void gdFsEntryErrFuncAllG(GDFS_ERRFUNC erfunc, void *obj);
Bool gdFsIsTrayOpenG(void);
/* poll now_work's request with get_cmd_stat, update its handle, and return
 * the state get_cmd_stat reports. the handle's own state can differ from it. a
 * completed GDFS_ACT_DAPOS request goes on to a head position request. where
 * the drive refuses that, the handle fails with GDD_ERR_RECOVER. a completed
 * GDFS_ACT_SUBCODE request fails with GDD_ERR_READ where the subcode holds no
 * position. a request that fails calls the global error callback, then the
 * handle's */
Sint32 gdFsGetStatG(void);
/* the little-endian 32-bit value at p */
Sint32 gdFsGetLE4(const Uint8 *p);

/* reset gdfs for a request on fsize bytes from frame address fad, as entry
 * fid. it marks gdfs open, but keeps its callbacks, transfer mode and
 * gdchn_wait. it returns gdfs, or null when gdfs is null or its request is
 * running */
GDFS gdFsReopenHn(GDFS gdfs, Sint32 fid, Sint32 fad, Sint32 fsize);
/* run the server until gdfs's request ends, and return how it ended. gdfs must
 * not be null. a request that completes returns GDD_ERR_OK, and one that fails
 * returns gdfs->err. an idle handle returns GDD_ERR_ILLREQ. a closed handle, or
 * any other state, returns GDD_ERR_FATAL. after more than 20 seconds without a
 * change to gdfs->trnsed, it returns GDD_ERR_TOUT */
Sint32 gdFsWaitCompleteReq(GDFS gdfs);
Sint32 gdFsSetTmode(GDFS gdfs, Sint32 tmode);

/* copy size bytes from src to dst, one at a time. unlike memcpy, src comes
 * first */
void gdFsMemcpy(const void *src, void *dst, Sint32 size);
/* the number of name's first entry in gf_dirrec, from 1, or 0 when none
 * matches. case matters only when exact is TRUE */
Sint32 gdFsSearchName(const char *name, GDFS_DIRREC gf_dirrec, Bool exact);
/* read the directory at frame address fad into gf_dirrec, a sector at a time
 * into buf. where gf_dirrec->dir_fad is fad already, it reads nothing and
 * returns GDD_ERR_OK. the directory's own record, its first, gives the bytes
 * to read. so any size above 0 reads it whole. each file's name must end in a
 * two-byte version, which the entry drops. each name must then fit in
 * GDD_FS_FNAMESIZE bytes.
 *
 * a failed read returns its error. dir_num then stays as it was, though
 * entries may be overwritten. it returns GDD_ERR_DIROVER where gf_dirrec
 * fills with a sector or a record of the directory left. dir_num is then
 * max_ent. either error clears dir_fad */
Sint32 gdFsGetDirEnt(Uint8 *buf, Sint32 fad, GDFS_DIRREC gf_dirrec,
                     Sint32 size);
/* the ISO 9660 sector where path's directory starts, or 0 when no directory
 * matches or a read fails. path starts with a slash or a backslash, which the
 * search skips. slashes and backslashes separate its names, which match
 * whatever their case. the path table is size bytes from frame address fad.
 *
 * the search reads the table into buf a sector at a time. a record that
 * reaches or crosses a sector's end waits for the next sector's read. where
 * the table's last record does so, that read lies past the table. the
 * record's bytes in the old sector move to just before buf. buf needs room
 * for one record before it */
Sint32 gdFsSearchPath(Uint8 *buf, Sint32 fad, Sint32 size, const char *path);
/* gdFsSearchPath, with path below first_name, a directory in the root, rather
 * than below the root. first_name is one name without a separator, and it
 * matches whatever its case */
Sint32 gdFsSearchPath_dds(Uint8 *buf, Sint32 fad, Sint32 size, const char *path,
                          const char *first_name);

const GD_DCF *gdFsGetGdDcf(void);
/* decode the head position from a frame's whole subcode into position. it
 * returns 0, or a negative value when the subcode holds no valid position */
Sint32 gdDecSubcode(Sint8 *subcode, struct subcode_position *position);

#endif
