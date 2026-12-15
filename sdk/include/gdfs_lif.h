/* the file system library's interface: the table of functions its public
 * calls go through */
#ifndef GDFS_LIF_H
#define GDFS_LIF_H
#include <sg_xpt.h>
#include <shinobi.h>

/* each member from Reinit on serves the gdFs call of its name. Init serves
 * gdFsInitOvl, which passes it the table as lif. gdg_fs_lif_tbl leaves the
 * three members before Init null */
struct GDS_FS_LIF {
    void (*QueryInterface)(void);
    void (*AddRef)(void);
    void (*Release)(void);
    Sint32 (*Init)(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                   void *dirbuf, GDFS_LIF *lif);
    Sint32 (*Reinit)(void);
    void (*Finish)(void);
    Sint32 (*SetGlobalErr)(Sint32 err);
    Sint32 (*ReadW)(Sint32 fad, Sint32 nsct, void *buf);
    Sint32 (*LoadDir)(const char *dirname, GDFS_DIRREC gf_dirrec);
    Sint32 (*LoadDirFast)(const char *dirname, GDFS_DIRREC gf_dirrec);
    Sint32 (*SetDir)(GDFS_DIRREC gf_dirrec);
    Sint32 (*GetDirInfo)(const char *name, GDFS_DIRINFO *dirinfo);
    GDFS (*GetWorkHn)(void);
    GDFS (*GetSysHn)(void);
    GDFS (*CreateHn)(GDFS gdfs, Sint32 fid, Sint32 fad, Sint32 fsize);
    GDFS (*Open)(const char *fname, GDFS_DIRREC gf_dirrec);
    GDFS (*OpenFast)(const char *fname, GDFS_DIRREC gf_dirrec);
    GDFS (*OpenRange)(Sint32 stsct, Sint32 nsct);
    void (*ExecServer)(void);
    Sint32 (*GetGlobalErr)(void);
    Sint32 (*GetToc)(Sint32 type, void *buf);
    Sint32 (*GetDrvStat)(void);
    Sint32 (*ReqDrvStat)(void);
    Sint32 (*DaPlay)(Sint32 st_track, Sint32 end_track, Sint32 reptime);
    Sint32 (*DaPlaySct)(Sint32 st_sct, Sint32 end_sct, Sint32 reptime);
    Sint32 (*DaStop)(void);
    Sint32 (*DaPause)(void);
    Sint32 (*DaRelease)(Sint32 reptime);
    Sint32 (*DaGetInfo)(GDFS_DAINFO *dainfo);
    void (*EntryErrFuncAll)(GDFS_ERRFUNC erfunc, void *obj);
    Bool (*IsTrayOpen)(void);
};

/* the library's table, which gdFsInitOvl makes the calls go through */
extern const GDFS_LIF gdg_fs_lif_tbl;

#endif
