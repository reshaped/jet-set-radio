/* the middleware player's interface: a player's handle, and the calls made
 * through it. nothing defines a function declared here. sofdec.h alone
 * includes the header, for MWPLY */
#ifndef SG_MWPLY_H
#define SG_MWPLY_H
#include <sg_xpt.h>

#define MWD_PLY_PRI_VBLNK (0x70)

typedef enum _mwe_ply_stat {
    MWE_PLY_STAT_STOP = 0,
    MWE_PLY_STAT_PREP = 1,
    MWE_PLY_STAT_PLAYING = 2,
    MWE_PLY_STAT_PLAYEND = 3,
    MWE_PLY_STAT_ERROR = 4
} MWE_PLY_STAT;

typedef struct {
    struct _mwply_if *vtbl;
} MW_PLY_OBJ;
typedef MW_PLY_OBJ *MWPLY;

typedef void (*MW_PLY_ERRFN)(void *obj, char *ecode);

typedef struct _mwply_if {
    void (*QueryInterface)();
    void (*AddRef)();
    void (*Release)();
    void (*VsyncHndl)(MWPLY ply);
    void (*ExecSvrHndl)(MWPLY ply);
    void (*Destroy)(MWPLY ply);
    void (*StartFname)(MWPLY ply, Sint8 *fname);
    void (*Stop)(MWPLY ply);
    MWE_PLY_STAT (*GetStat)(MWPLY ply);
    void (*GetTime)(MWPLY ply, Sint32 *ncount, Sint32 *tscale);
    void (*Pause)(MWPLY ply, Sint32 sw);
    void (*SetOutVol)(MWPLY ply, Sint32 vol);
    Sint32 (*GetOutVol)(MWPLY ply);
    void (*SetOutPan)(MWPLY ply, Sint32 chno, Sint32 pan);
    Sint32 (*GetOutPan)(MWPLY ply, Sint32 chno);
} MWD_IF;

#define mwPlyDestroy(ply) (*(ply)->vtbl->Destroy)((ply))
#define mwPlyStartFname(ply, fname) (*(ply)->vtbl->StartFname)((ply), (fname))
#define mwPlyStop(ply) (*(ply)->vtbl->Stop)((ply))
#define mwPlyGetStat(ply) (*(ply)->vtbl->GetStat)((ply))
#define mwPlyGetTime(ply, ncount, tscale)                                      \
    (*(ply)->vtbl->GetTime)((ply), (ncount), (tscale))
#define mwPlySetOutVol(ply, vol) (*(ply)->vtbl->SetOutVol)((ply), (vol))

void mwPlyStartFrame(void);
void mwPlyEntryErrFunc(MW_PLY_ERRFN errfn, void *obj);
void mwPlyExecServer(void);
void mwPlyInitSystem(void);
void mwPlyExitSystem(void);

void mwPlySh4CpyMem(void *destination, const void *source, Sint32 size);

#endif
