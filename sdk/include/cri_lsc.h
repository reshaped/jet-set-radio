/* CRI's linking stream controller, LSC 1.02. a handle reads a queue of gdFs
 * files, one after another, into one stream joint */
#ifndef CRI_LSC_H
#define CRI_LSC_H
#include <shinobi.h>
#include <sg_xpt.h>
#include <sj.h>

/* the most files a handle's queue holds */
#define LSC_STM_MAX 16
/* how many handles LSC has */
#define LSC_OBJ_MAX 8
/* the bytes of a file's name the queue keeps. it cuts a longer name to
 * that many. a name of that length or more is kept with no terminator */
#define LSC_FNAME_MAX 32

/* a handle's states: stopped, started with no file left to read, reading its
 * files, and failed */
#define LSC_STAT_STOP 0
#define LSC_STAT_WAIT 1
#define LSC_STAT_EXEC 2
#define LSC_STAT_ERR 3

/* a queued file's states: not yet read, being read, and read to its end */
#define LSC_STM_STAT_WAIT 0
#define LSC_STM_STAT_READ 1
#define LSC_STM_STAT_END 2

/* an error function. obj is what LSC_EntryErrFunc was given with it, and
 * msg the error's text */
typedef void (*LSC_ERRFN)(void *obj, char *msg);
/* a status function. LSC_CallStatFunc calls it with the obj1 and obj2 that
 * LSC_EntryChgStatFunc was given */
typedef void (*LSC_STATFN)(void *obj1, void *obj2);

/* a queued file */
typedef struct _lsc_sinfo {
    Sint32 sid; /* the file's stream ID */
    char fname[LSC_FNAME_MAX];
    Sint32 stat; /* LSC_STM_STAT_WAIT to LSC_STM_STAT_END */
    Sint32 rdsct; /* the sectors read, counted as each read ends */
} LSC_SINFO;

typedef GDFS LSC_FP;

/* a handle. sinfo is a ring of LSC_STM_MAX slots. the queue is the nstm
 * slots from rpos on */
typedef struct _lsc_obj {
    Sint8 used; /* TRUE while the handle is in use */
    Sint8 stat; /* LSC_STAT_STOP to LSC_STAT_ERR */
    Sint8 rdflg; /* TRUE while a read is under way */
    Sint8 lpflg; /* the loop flag, which LSC_SetLpFlg sets */
    Sint8 pause; /* TRUE while LSC_ExecServer skips the handle */
    Sint8 rsv1;
    Sint16 rsv2;
    SJ sj; /* the joint the files are read into */
    SJCK ck; /* the free chunk that the read under way fills */
    /* the flow limit. a read starts only while at most this many of sj's
     * bsize bytes are not free */
    Sint32 bufmin;
    Sint32 bsize; /* the bytes sj had free when the handle was created */
    Sint32 wpos; /* the slot the next file queued takes */
    Sint32 rpos; /* the slot of the queue's first file */
    Sint32 nstm; /* the files in the queue */
    LSC_FP fp; /* the queue's first file once it is open, or null */
    Sint32 fsct; /* fp's size in sectors */
    Sint32 reqsct; /* gdFsReqRd32's result for the last read requested */
    LSC_SINFO sinfo[LSC_STM_MAX];
} LSC_OBJ;
typedef LSC_OBJ *LSC;

/* the function LSC_EntryChgStatFunc was given, or null, and its two
 * arguments */
extern LSC_STATFN lsc_stat_func;
extern void *lsc_stat_obj1;
extern void *lsc_stat_obj2;

/* a call that reports an error formats its text, such as "E0003: Illigal
 * parameter lsc=NULL". it passes the text to the function LSC_EntryErrFunc
 * was given, if any */

/* pairs of LSC_Init and LSC_Finish nest. the outermost LSC_Init frees every
 * handle, and leaves LSC with no error function. the outermost LSC_Finish
 * destroys every handle in use, and leaves LSC with no error function too */
void LSC_Init(void);
void LSC_Finish(void);
/* set the function that takes LSC's errors, and the obj it is passed. a null
 * func clears both */
void LSC_EntryErrFunc(LSC_ERRFN func, void *obj);
/* create a stopped handle with an empty queue, which reads into sj. its
 * flow limit starts at eight tenths of the bytes sj has free. it reports a
 * null sj, or no free handle, and returns null */
LSC LSC_Create(SJ sj);
/* stop the handle and free it. sj stays the caller's. a null lsc is
 * ignored */
void LSC_Destroy(LSC lsc);
/* add the file fname to the queue's end, and return its stream ID. a
 * handle in LSC_STAT_WAIT becomes LSC_STAT_EXEC. it reports a null lsc or
 * fname, and returns -1. a full queue returns -1 with no report.
 *
 * the ID is one more than the ID in the slot before wpos, or 0 after
 * 0x7fffffff. the slot before wpos holds the file queued last. a new
 * handle's slots hold 0, so its first file gets 1. LSC_Stop moves wpos back
 * to slot 0 and keeps the slots' IDs. the next file's ID then follows the ID
 * in slot LSC_STM_MAX - 1. it can repeat an earlier file's */
Sint32 LSC_EntryFname(LSC lsc, char *fname);
/* start the handle. it becomes LSC_STAT_EXEC, or LSC_STAT_WAIT while its
 * queue is empty. a handle that isn't stopped is stopped first, which
 * empties its queue. a null lsc is reported */
void LSC_Start(LSC lsc);
/* stop the handle. it stops the read under way, closes the file being read
 * and empties the queue. the room that read took from sj's free line isn't
 * put back. a null lsc is reported */
void LSC_Stop(LSC lsc);
/* pause the handle if sw is TRUE, and resume it for any other sw.
 * LSC_ExecServer skips a paused handle. pausing doesn't stop a read under
 * way. a null lsc is reported */
void LSC_Pause(LSC lsc, Sint32 sw);
/* advance each handle in LSC_STAT_EXEC that isn't paused, with every
 * interrupt masked. a handle opens its queue's first file, and reads it
 * into sj a request at a time. a request starts only within the flow limit,
 * and asks for whole 2048-byte sectors. a read that gdFs fails is reported,
 * and the handle becomes LSC_STAT_ERR.
 *
 * a file read to its end is closed, and leaves the queue. if the queue is
 * then empty, the server calls LSC_CallStatFunc, and the handle becomes
 * LSC_STAT_WAIT. while the loop flag is TRUE, the server then queues the
 * file again. it does so whether or not the queue emptied */
/* @bug a file that won't open is reported, and the server goes on with the
 * handle's null fp: it asks gdFs for the file's size and requests a read.
 * each later step reports E0007, and the handle stays LSC_STAT_EXEC. a file
 * whose size gdFs can't give is reported too, and fsct is set from the local
 * gdFs was to fill. the port returns after either report, with no file
 * open, and tries the file again at the next step */
void LSC_ExecServer(void);
/* the handle's state, LSC_STAT_STOP to LSC_STAT_ERR. it reports a null lsc,
 * and returns -1 */
Sint32 LSC_GetStat(LSC lsc);
/* the files in the queue. it reports a null lsc, and returns -1 */
Sint32 LSC_GetNumStm(LSC lsc);
/* the stream ID of the queue's file number no, counted from 0 at its first.
 * it reports a null lsc, or a no outside the queue, and returns -1 */
Sint32 LSC_GetStmId(LSC lsc, Sint32 no);
/* the name, the state and the sectors read of the file whose stream ID is
 * sid. each looks through all LSC_STM_MAX slots of sinfo, and takes the
 * first that holds sid. a slot keeps its file's record after the file has
 * left the queue. so sid may name a file already read.
 *
 * each reports a null lsc, or a sid that no slot holds. on either report
 * LSC_GetStmFname returns null, LSC_GetStmStat -1 and LSC_GetStmRdSct 0 */
char *LSC_GetStmFname(LSC lsc, Sint32 sid);
Sint32 LSC_GetStmStat(LSC lsc, Sint32 sid);
Sint32 LSC_GetStmRdSct(LSC lsc, Sint32 sid);
/* set the flow limit to min bytes, from 0 to the handle's bsize. it reports
 * a min outside that range, or a null lsc, and leaves the limit as it was */
void LSC_SetFlowLimit(LSC lsc, Sint32 min);
/* the flow limit, in bytes. it reports a null lsc, and returns -1 */
Sint32 LSC_GetFlowLimit(LSC lsc);
/* set the function LSC_CallStatFunc calls, and its two arguments. a null
 * func clears all three */
void LSC_EntryChgStatFunc(LSC_STATFN func, void *obj1, void *obj2);
/* call the function LSC_EntryChgStatFunc was given, if any */
void LSC_CallStatFunc(void);
/* set the handle's loop flag to sw. while it is TRUE, LSC_ExecServer queues
 * each file again once it is read. a null lsc is reported */
void LSC_SetLpFlg(LSC lsc, Sint32 sw);

#endif
