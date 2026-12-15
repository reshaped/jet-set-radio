/* LSC's file calls. each only calls the gdFs function of its name, as
 * LSC_FsOpen calls gdFsOpen */
#ifndef LSC_FS_H
#define LSC_FS_H

#include <sg_xpt.h>
#include <shinobi.h>

GDFS LSC_FsOpen(const char *name, GDFS_DIRREC dir);
void LSC_FsClose(GDFS fp);
Sint32 LSC_FsReqRd32(GDFS fp, Sint32 count, void *buf);
Sint32 LSC_FsGetStat(GDFS fp);
Sint32 LSC_FsGetNumRd(GDFS fp);
Sint32 LSC_FsStopRd(GDFS fp);
Bool LSC_FsGetFileSize(GDFS fp, Sint32 *bytes);
Bool LSC_FsGetFileSctSize(GDFS fp, Sint32 *count);

#endif
