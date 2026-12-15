#include <lsc_fs.h>

GDFS LSC_FsOpen(const char *name, GDFS_DIRREC dir)
{
    return gdFsOpen(name, dir);
}

void LSC_FsClose(GDFS fp)
{
    gdFsClose(fp);
}

Sint32 LSC_FsReqRd32(GDFS fp, Sint32 count, void *buf)
{
    return gdFsReqRd32(fp, count, buf);
}

Sint32 LSC_FsGetStat(GDFS fp)
{
    return gdFsGetStat(fp);
}

Sint32 LSC_FsGetNumRd(GDFS fp)
{
    return gdFsGetNumRd(fp);
}

Sint32 LSC_FsStopRd(GDFS fp)
{
    return gdFsStopRd(fp);
}

Bool LSC_FsGetFileSize(GDFS fp, Sint32 *bytes)
{
    return gdFsGetFileSize(fp, bytes);
}

Bool LSC_FsGetFileSctSize(GDFS fp, Sint32 *count)
{
    return gdFsGetFileSctSize(fp, count);
}
