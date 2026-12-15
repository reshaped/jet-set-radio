/* the backup library's calls, over the VMS file system. a call that reads or
 * writes a card queues a command for the drive and returns. each call of
 * buExecServer then gives the command a turn */
#include <kaede.h>
#include <machine.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <vmsfs.h>

const char buBuild[] = "\nbu Ver 1.47 Build:May 25 1999 17:27:29\nVMS File "
                       "System for Application(dynamic work alloc) ";
/* the kdSetHandler slot that buInit gives buExecServer */
const Uint32 buHandlerNo = 20;
/* buBuild's version, 1.47, as buGetVersion returns it */
static Uint32 library_version = 0x10047;
Uint32 buInitializeFlag = 0;
/* buExecServer's masks of drives, bit n for drive n. each of its calls moves
 * drives_ready to drives_last_ready. drives_ready then takes the drives of
 * buUseDrive that hold a storage device */
static Uint32 drives_last_ready;
static Uint32 drives_ready;
/* the drives with a new card to mount, or to connect, once their command
 * ends */
static Uint32 drives_to_mount;
/* the drives with a card's removal to report once their command ends */
static Uint32 drives_to_report;
/* buInit's work area, or null. with null, buExecServer queues a new card's
 * connect in place of its mount. the caller then mounts the card with
 * buMountDisk, which gives the card's drive a work area */
void *buWorkTop;
Uint32 buUseDrive;

void buInterruptHandler(void *arg);
Sint32 buConnect(Sint32 drive);
Sint32 buExitForce(void);

/* nothing registers it or calls it. buInit gives kdSetHandler buExecServer
 * itself */
void buInterruptHandler(void *arg)
{
    buExecServer();
}

/* vmsfs_init returns only BUD_ERR_OK, so buInit does too. a func that isn't
 * null always runs, with every interrupt masked */
Sint32 buInit(Sint32 capacity, Sint32 drives, void *work, BU_INITCALLBACK func)
{
    Sint32 result;
    Sint32 mask = get_imask();

    set_imask(IMASK_ALL);
    buUseDrive = drives;
    buWorkTop = work;
    drives_last_ready = 0;
    drives_ready = 0;
    drives_to_mount = 0;
    drives_to_report = 0;
    vmsfs_c_init(drives);
    result = vmsfs_init(capacity, drives, work);
    kdSetHandler(buHandlerNo, buExecServer);
    if (result == BUD_ERR_OK && func != NULL) {
        func();
    }
    buInitializeFlag = true;
    set_imask(mask);
    return result;
}

void buDisableServer(void)
{
    Sint32 mask = get_imask();

    set_imask(IMASK_ALL);
    kdSetHandler(buHandlerNo, NULL);
    set_imask(mask);
}

Sint32 buExitForce(void)
{
    buInitializeFlag = false;
    kdSetHandler(buHandlerNo, NULL);
    vmsfs_c_exit();
    return vmsfs_exit();
}

Sint32 buExit(void)
{
    Sint32 drive;

    for (drive = 0; drive < VMSFS_DRIVES; ++drive) {
        if (vmsfs_c_getstate(drive) != BUD_STAT_READY) {
            return BUD_ERR_BUSY;
        }
    }
    return buExitForce();
}

void buExecServer(void)
{
    Sint32 drive;
    Uint32 idle;
    Uint32 changed;
    Sint32 bit;
    Sint32 (*mount_or_connect)(Sint32 drive);

    if (!buInitializeFlag) {
        return;
    }
    if (buWorkTop != NULL) {
        mount_or_connect = buMount;
    } else {
        mount_or_connect = buConnect;
    }
    vmsfs_c_synch();
    drives_last_ready = drives_ready;
    drives_ready = vmsfs_isready();
    drives_ready &= buUseDrive;
    idle = 0;
    for (drive = 0, bit = 1; drive < VMSFS_DRIVES; ++drive, bit <<= 1) {
        idle |= buStat(drive) == BUD_STAT_READY ? bit : 0;
    }
    changed = (drives_last_ready ^ drives_ready) & drives_ready;
    for (drive = 0, bit = 1; drive < VMSFS_DRIVES; ++drive, bit <<= 1) {
        if (changed & bit) {
            if (idle & bit) {
                mount_or_connect(drive);
                drives_to_mount &= ~bit;
            } else {
                drives_to_mount |= bit;
            }
        }
        if (idle & bit) {
            if (drives_to_mount & bit) {
                mount_or_connect(drive);
                drives_to_mount &= ~bit;
            }
        }
    }
    changed = (drives_ready ^ drives_last_ready) & drives_last_ready;
    for (drive = 0, bit = 1; drive < VMSFS_DRIVES; ++drive, bit <<= 1) {
        if (changed & bit) {
            if (idle & bit) {
                vmsfs_c_execcallback(drive, BUD_OP_UNMOUNT, BUD_ERR_OK);
                drives_to_report &= ~bit;
            } else {
                drives_to_report |= bit;
            }
        }
        if (idle & bit) {
            if (drives_to_report & bit) {
                vmsfs_c_execcallback(drive, BUD_OP_UNMOUNT, BUD_ERR_OK);
                drives_to_report &= ~bit;
            }
        }
    }
}

void buSetCompleteCallback(BU_COMPLETECALLBACK func)
{
    vmsfs_c_setcompletecallback(func);
}

void buSetProgressCallback(BU_PROGRESSCALLBACK func)
{
    vmsfs_c_setprogresscallback(func);
}

void buSetCallbackParam(Uint32 param)
{
    vmsfs_c_setcallbackparam(param);
}

Uint32 buGetVersion(void)
{
    return library_version;
}

Sint32 buIsReady(Sint32 drive)
{
    return vmsfs_ismount(drive);
}

Sint32 buMount(Sint32 drive)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_MOUNT);
    vmsfs_c_setparam(drive, drive, 0, 0, 0, 0, 0);
    return BUD_ERR_OK;
}

/* queue a connect of drive's card, which reads the card's capacity and
 * leaves the card unmounted. buMountDisk's vmsfs_setwork needs the capacity */
Sint32 buConnect(Sint32 drive)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_CONNECT);
    vmsfs_c_setparam(drive, drive, 0, 0, 0, 0, 0);
    return BUD_ERR_OK;
}

Sint32 buRemount(Sint32 drive)
{
    return buMount(drive);
}

Sint32 buUnmount(Sint32 drive)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_unmount(drive);
}

Sint32 buIsFormat(Sint32 drive)
{
    return vmsfs_isformat(drive);
}

Sint32 buFormatDisk(Sint32 drive, const Uint8 *volume, Sint32 icon,
                    const BUS_TIME *time, Uint32 flag)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_FORMATDISK);
    vmsfs_c_setparam(drive, drive, (Sint32)volume, icon, (Sint32)time, flag, 0);
    vmsfs_c_setvolume(drive, volume);
    vmsfs_c_settime(drive, time);
    return BUD_ERR_OK;
}

Sint32 buGetDiskInfo(Sint32 drive, BUS_DISKINFO *info)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_getinfo(drive, info);
}

Sint32 buGetDiskFree(Sint32 drive, Sint32 type)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_diskfree(drive, type);
}

Sint32 buFindFirstFile(Sint32 drive, char *fname)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_findfirst(drive, fname);
}

Sint32 buFindNextFile(Sint32 drive, char *fname)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_findnext(drive, fname);
}

Sint32 buFindFirstFileEx(Sint32 drive, char *fname, BUS_FILEINFO *finfo)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_findfirst_ex(drive, fname, finfo);
}

Sint32 buFindNextFileEx(Sint32 drive, char *fname, BUS_FILEINFO *finfo)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_findnext_ex(drive, fname, finfo);
}

Sint32 buFindExecFile(Sint32 drive, char *fname)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_xfind(drive, fname);
}

Sint32 buOpenFile(Sint32 drive, const char *fname, BUFILE *file)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_fopen(drive, fname, file);
}

Sint32 buCreateFile(Sint32 drive, const char *fname, BUS_TIME *time,
                    BUFILE *file)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_fcreate(drive, fname, time, file);
}

Sint32 buCreateExecFile(Sint32 drive, const char *fname, BUS_TIME *time,
                        BUFILE *file)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_xcreate(drive, fname, time, file);
}

Sint32 buSetFileParam(BUFILE file, Uint16 hdrofs, Uint8 copyflag)
{
    if (vmsfs_c_getstate(file->drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_fsetparam(file, hdrofs, copyflag);
}

Sint32 buCloseFile(BUFILE file)
{
    Sint32 drive = file->drive;

    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_CLOSEFILE);
    vmsfs_c_setparam(drive, (Sint32)file, 1, 0, 0, 0, 0);
    return BUD_ERR_OK;
}

Sint32 buReadFile(BUFILE file, void *buf, Uint32 nblock)
{
    Sint32 drive = file->drive;

    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_READFILE);
    vmsfs_c_setparam(drive, (Sint32)file, (Sint32)buf, nblock, 0, 0, 0);
    return BUD_ERR_OK;
}

Sint32 buWriteFile(BUFILE file, const void *buf, Uint32 nblock)
{
    Sint32 drive = file->drive;

    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_WRITEFILE);
    vmsfs_c_setparam(drive, (Sint32)file, (Sint32)buf, nblock, 0, 0, 0);
    return BUD_ERR_OK;
}

Sint32 buDeleteFile(Sint32 drive, const char *fname)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_DELETEFILE);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, 0, 0, 0, 0);
    vmsfs_c_setfname(drive, fname, fname);
    return BUD_ERR_OK;
}

Sint32 buDeleteFileEx(Sint32 drive, const char **fname, Sint32 nfiles)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_DELETEFILEEX);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, nfiles, 0, 0, 0);
    return BUD_ERR_OK;
}

Sint32 buSetFileAttr(Sint32 drive, const char *fname, Uint16 hdrofs,
                     Uint8 copyflag)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_SETFILEATTR);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, hdrofs, copyflag, 0, 0);
    vmsfs_c_setfname(drive, fname, fname);
    return BUD_ERR_OK;
}

Sint32 buIsExistFile(Sint32 drive, const char *fname)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_fisexist(drive, fname);
}

Sint32 buGetFileInfo(Sint32 drive, const char *fname, BUS_FILEINFO *finfo)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_fgetinfo(drive, fname, finfo);
}

Sint32 buStat(Sint32 drive)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_STAT_BUSY;
    }
    return BUD_STAT_READY;
}

Sint32 buGetLastError(Sint32 drive)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return buLastError[drive];
}

Sint32 buRenameFile(Sint32 drive, const char *from, const char *to)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_RENAMEFILE);
    vmsfs_c_setparam(drive, drive, (Sint32)from, (Sint32)to, 0, 0, 0);
    vmsfs_c_setfname(drive, from, to);
    return BUD_ERR_OK;
}

Sint32 buGetFileSize(Sint32 drive, const char *fname)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    return vmsfs_fgetsize(drive, fname);
}

Sint32 buDefragDisk(Sint32 drive, void *work)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_DEFRAGDISK);
    vmsfs_c_setparam(drive, drive, (Sint32)work, 0, 0, 0, 0);
    return BUD_ERR_OK;
}

Sint32 buLoadFile(Sint32 drive, const char *fname, void *buf, Uint32 nblock)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_LOADFILE);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, (Sint32)buf, nblock, 0, 0);
    vmsfs_c_setfname(drive, fname, fname);
    return BUD_ERR_OK;
}

Sint32 buSaveFile(Sint32 drive, const char *fname, const void *buf,
                  Uint32 nblock, BUS_TIME *time, Uint32 flag)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_SAVEFILE);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, (Sint32)buf, nblock,
                     (Sint32)time, flag);
    vmsfs_c_setfname(drive, fname, fname);
    vmsfs_c_settime(drive, time);
    return BUD_ERR_OK;
}

Sint32 buSaveExecFile(Sint32 drive, const char *fname, const void *buf,
                      Uint32 nblock, BUS_TIME *time, Uint32 flag)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_SAVEEXECFILE);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, (Sint32)buf, nblock,
                     (Sint32)time, flag);
    vmsfs_c_setfname(drive, fname, fname);
    vmsfs_c_settime(drive, time);
    return BUD_ERR_OK;
}

Sint32 buLoadFileEx(Sint32 drive, const char *fname, void *buf, Uint32 start,
                    Uint32 nblock)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_LOADFILEEX);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, (Sint32)buf, start, nblock,
                     0);
    vmsfs_c_setfname(drive, fname, fname);
    return BUD_ERR_OK;
}

Sint32 buRewriteExecFile(Sint32 drive, const char *fname, const void *buf,
                         Uint32 start, Uint32 nblock)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_REWRITEEXECFILE);
    vmsfs_c_setparam(drive, drive, (Sint32)fname, (Sint32)buf, start, nblock,
                     0);
    vmsfs_c_setfname(drive, fname, fname);
    return BUD_ERR_OK;
}

/* queue a read of every block of drive's card into buf, 512 bytes for each.
 * buWriteDiskImage queues a write of every block from buf */
Sint32 buReadDiskImage(Sint32 drive, void *buf)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_READIMAGE);
    vmsfs_c_setparam(drive, drive, (Sint32)buf, 0, 0, 0, 0);
    return BUD_ERR_OK;
}

Sint32 buWriteDiskImage(Sint32 drive, const void *buf)
{
    if (vmsfs_c_getstate(drive)) {
        return BUD_ERR_BUSY;
    }
    vmsfs_c_setfunc(drive, BUD_OP_WRITEIMAGE);
    vmsfs_c_setparam(drive, drive, (Sint32)buf, 0, 0, 0, 0);
    return BUD_ERR_OK;
}

void buSetPrintFunc(void (*func)(const char *str))
{
    _vmsfs_dbg_out = func;
}

void buSetRetryCount(Sint32 count)
{
    vmsfs_setretry(count);
}

Sint32 buMountDisk(Sint32 drive, void *addr, Sint32 size)
{
    Sint32 result = vmsfs_setwork(drive, addr, size);

#ifdef NONMATCHING
    return result == BUD_ERR_OK ? buMount(drive) : result;
#else
    if (result == BUD_ERR_OK) {
        buMount(drive);
    }
    /* with no return statement, buMountDisk returns what R0 holds:
     * vmsfs_setwork's error, or buMount's result */
    /* NOLINTNEXTLINE(clang-diagnostic-return-type) */
#endif
}

Sint32 buUnmountDisk(Sint32 drive)
{
    return buUnmount(drive);
}
