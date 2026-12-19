#ifndef JGR_ARCHIVES_GDROM_H
#define JGR_ARCHIVES_GDROM_H

/* the SDK's file handle and directory table, for the GD-ROM file system calls
 * the game makes (sdk/include/shinobi.h) */
typedef struct GDS_FS_HANDLE GdFile;
typedef struct GDS_FS_DIRREC_TBL GdDirectory;

#define GD_SECTOR_BYTES 2048
/* gdFsGetDrvStat's result while the tray is open: the SDK's GDD_DRVSTAT_OPEN */
enum { GD_DRIVE_OPEN = 6 };
/* gdFsGetStat returns the SDK's GDD_STAT_* values. */
enum {
    GD_REQUEST_IDLE, /* no request */
    GD_REQUEST_COMPLETE, /* a request that has finished */
    GD_REQUEST_READ, /* a read under way */
    GD_REQUEST_BUSY = 4 /* the drive is retrying the request */
};

/* start the file system. work holds the handles of max_files open files, and
 * directory holds max_entries entries of the current directory. both stay in
 * use until gdFsFinish. work must be 32-byte aligned. it returns 0, or a
 * negative error */
int gdFsInit(int max_files, void *work, int max_entries, void *directory);
/* have the library call callback with arg and the error when a request fails,
 * on any handle */
void gdFsEntryErrFuncAll(void (*callback)(void *, int), void *arg);
/* close every handle, then the library */
void gdFsFinish(void);

/* make buffer an empty directory table with room for max_entries entries,
 * and return it. buffer needs 20 bytes, and 44 more for each entry */
GdDirectory *gdFsCreateDirhn(void *buffer, int max_entries);
/* load the directory name into dir, or into the current directory when dir is
 * null. a name that starts with a backslash is a path from the root. it
 * returns 0, or a negative error */
int gdFsLoadDir(const char *name, GdDirectory *dir);
/* gdFsLoadDir with a null dir */
int gdFsChangeDir(const char *name);

/* open the file name of dir, or of the current directory when dir is null.
 * it returns null when no entry has that name, or when every handle is open */
GdFile *gdFsOpen(const char *name, GdDirectory *dir);
/* store the file's size in bytes in *size, and return nonzero. for a null or
 * closed file it stores nothing and returns 0 */
int gdFsGetFileSize(GdFile *file, int *size);
/* stop the handle's request, if one is running, and close the handle. a null
 * file does nothing */
void gdFsClose(GdFile *file);

/* read the file's next sectors into address, and wait for them. sectors is
 * the most to read. it returns 0, or a negative error */
int gdFsRead(GdFile *file, int sectors, void *address);
/* start the same read, and return without waiting. address must be 32-byte
 * aligned. it returns the sectors the read will take, which stop at the
 * file's end, or a negative error. it returns 0 when no read starts */
int gdFsReqRd32(GdFile *file, int sectors, void *address);
/* the state of the handle's request, from GD_REQUEST_IDLE up. for a null or
 * closed file it returns a negative error */
int gdFsGetStat(GdFile *file);

/* start a drive-state request on the system handle, and return without
 * waiting. it returns 0 once the request starts, or a negative error */
int gdFsReqDrvStat(void);
/* the system handle, which the library's own requests run on. gdFsGetStat
 * tells when one has finished */
GdFile *gdFsGetSysHn(void);
/* the drive's state, or -1 when the drive gives none */
int gdFsGetDrvStat(void);

#define GDFS_TOC_HD_AREA 1
/* read the disc's table of contents of that type into buffer, and wait for
 * it. it returns 0, or a negative error */
int gdFsGetToc(int type, void *buffer);

#endif
