/* the GD file system's calls that reach the library through its interface */
#include <gdfs_lif.h>
#include <sg_xpt.h>
#include <shinobi.h>

/* the library's interface, or null while the library is closed: before
 * gdFsInitOvl, and after gdFsFinish */
static GDFS_LIF *gdfs_lif = NULL;

Sint32 gdFsReadW(Sint32 fad, Sint32 nsct, void *buf)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->ReadW(fad, nsct, buf);
    }
    return 0;
}

Sint32 gdFsSetGlobalErr(Sint32 err)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->SetGlobalErr(err);
    }
    return 0;
}

Sint32 gdFsGetGlobalErr(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->GetGlobalErr();
    }
    return 0;
}

Sint32 gdFsInitOvl(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                   void *dirbuf)
{
    Sint32 ret;

    gdfs_lif = (GDFS_LIF *)&gdg_fs_lif_tbl;
    ret = gdfs_lif->Init(max_open, gdfs_work, max_dirent, dirbuf, gdfs_lif);
    return ret;
}

Sint32 gdFsReinit(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->Reinit();
    }
    return GDD_ERR_INIT;
}

void gdFsFinish(void)
{
    if (gdfs_lif != NULL) {
        gdfs_lif->Finish();
        gdfs_lif = NULL;
    }
}

GDFS gdFsCreateHn(GDFS gdfs, Sint32 fid, Sint32 fad, Sint32 fsize)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->CreateHn(gdfs, fid, fad, fsize);
    }
    return NULL;
}

Sint32 gdFsLoadDir(const char *dirname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->LoadDir(dirname, gf_dirrec);
    }
    return 0;
}

Sint32 gdFsLoadDirFast(const char *dirname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->LoadDirFast(dirname, gf_dirrec);
    }
    return 0;
}

Sint32 gdFsSetDir(GDFS_DIRREC gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->SetDir(gf_dirrec);
    }
    return 0;
}

Sint32 gdFsGetDirInfo(const char *name, GDFS_DIRINFO *dirinfo)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->GetDirInfo(name, dirinfo);
    }
    return 0;
}

GDFS gdFsOpen(const char *fname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->Open(fname, gf_dirrec);
    }
    return NULL;
}

GDFS gdFsOpenFast(const char *fname, GDFS_DIRREC gf_dirrec)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->OpenFast(fname, gf_dirrec);
    }
    return NULL;
}

GDFS gdFsOpenRange(Sint32 stsct, Sint32 nsct)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->OpenRange(stsct, nsct);
    }
    return NULL;
}

GDFS gdFsGetWorkHn(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->GetWorkHn();
    }
    return NULL;
}

GDFS gdFsGetSysHn(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->GetSysHn();
    }
    return NULL;
}

void gdFsExecServer(void)
{
    if (gdfs_lif != NULL) {
        gdfs_lif->ExecServer();
    }
}

void gdFsEntryErrFuncAll(GDFS_ERRFUNC erfunc, void *obj)
{
    if (gdfs_lif != NULL) {
        gdfs_lif->EntryErrFuncAll(erfunc, obj);
    }
}

Sint32 gdFsGetToc(Sint32 type, void *buf)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->GetToc(type, buf);
    }
    return 0;
}

Sint32 gdFsGetDrvStat(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->GetDrvStat();
    }
    return 0;
}

Sint32 gdFsReqDrvStat(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->ReqDrvStat();
    }
    return 0;
}

Sint32 gdFsDaPlay(Sint32 st_track, Sint32 end_track, Sint32 reptime)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->DaPlay(st_track, end_track, reptime);
    }
    return 0;
}

Sint32 gdFsDaPlaySct(Sint32 st_sct, Sint32 end_sct, Sint32 reptime)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->DaPlaySct(st_sct, end_sct, reptime);
    }
    return 0;
}

Sint32 gdFsDaStop(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->DaStop();
    }
    return 0;
}

Sint32 gdFsDaPause(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->DaPause();
    }
    return 0;
}

Sint32 gdFsDaRelease(Sint32 reptime)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->DaRelease(reptime);
    }
    return 0;
}

Sint32 gdFsDaGetInfo(GDFS_DAINFO *dainfo)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->DaGetInfo(dainfo);
    }
    return 0;
}

Bool gdFsIsTrayOpen(void)
{
    if (gdfs_lif != NULL) {
        return gdfs_lif->IsTrayOpen();
    }
    return FALSE;
}
