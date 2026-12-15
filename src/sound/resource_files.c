#include "sound/driver.h"
#include "archives/gdrom.h"
#include "archives/buffers.h"
#include "sound/resources.h"
#include "task/pool.h"
#include "game.h"

/* config_buffer's size: the work area syCfgInit takes, SYD_BT_CFG_WORKSIZE */
enum { CONFIG_WORK_BYTES = 0x4000 };

int sound_result, config_result, file_result;
int adx_active, sound_active, config_active;
int midi_active, shots_active, streams_active;
unsigned char config_buffer[CONFIG_WORK_BYTES];

void *read_resource(const char *name, int *size)
{
    GdFile *file = gdFsOpen(name, 0);
#ifdef NONMATCHING
    unsigned sectors;
    void *data;
    if (!file) {
        return 0;
    }
    if (!size || !gdFsGetFileSize(file, size) || *size <= 0) {
        gdFsClose(file);
        return 0;
    }
    sectors = ((unsigned)*size + GD_SECTOR_BYTES - 1) / GD_SECTOR_BYTES;
    data = syMalloc(sectors * GD_SECTOR_BYTES);
    if (data) {
        file_result = gdFsRead(file, sectors, data);
        if (file_result) {
            syFree(data);
            data = 0;
        }
    }
#else
    int sectors, status;
    void *data;
    /* @bug a missing file ends the game only while sound_result is nonzero.
     * otherwise the null file goes on to gdFsGetFileSize */
    if (!file && sound_result) {
        resource_error();
    }
    file_result = gdFsGetFileSize(file, size);
    sectors = *size / GD_SECTOR_BYTES + 1;
    data = syMalloc(sectors * GD_SECTOR_BYTES);
    if (data) {
        gdFsReqRd32(file, sectors, data);
        for (;;) {
            status = gdFsGetStat(file);
            if (status == GD_REQUEST_COMPLETE) {
                break;
            }
            if (status != GD_REQUEST_READ && status != GD_REQUEST_IDLE) {
                resource_error();
            }
        }
    }
#endif
    gdFsClose(file);
    return data;
}

void load_sound_driver(const char *name)
{
    int size = 0;
    SDMEMBLK block;
    void *data = read_resource(name, &size);
    if (!data) {
        resource_error();
#ifdef NONMATCHING
        return;
#endif
    }
    CHECK_SOUND(sdMemBlkCreate(&block));
    CHECK_SOUND(sdMemBlkSetPrm(block, data, size, SOUND_TRANSFER_SYNC, 0));
    CHECK_SOUND(sdDrvInit(block));
    CHECK_SOUND(sdMemBlkDestroy(block));
    if (data) {
        syFree(data);
    }
}

void load_sound_map(const char *name)
{
    int size = 0;
    SDMEMBLK block;
    void *data = read_resource(name, &size);
    if (!data) {
        tray_open = 1;
        return;
    }
    CHECK_SOUND(sdMemBlkCreate(&block));
    CHECK_SOUND(sdMemBlkSetPrm(block, data, size, SOUND_TRANSFER_SYNC, 0));
    CHECK_SOUND(sdMultiUnitDownload(block));
    /* @bug the block is never destroyed, so one of the library's block records
     * stays taken */
    if (data) {
        syFree(data);
    }
}
