#include "sound/driver.h"
#include "archives/gdrom.h"
#include "selector.h"
#include "task/pool.h"

/* @bug each load rounds its buffer up to READ_UNIT bytes and passes gdFsRead
 * its size in READ_UNITs. gdFsRead counts 2048-byte sectors and reads the
 * file's last one whole, up to 1536 bytes past the buffer */
enum { READ_UNIT = 512 };

int selector_read_size(int size)
{
    return ((size + (READ_UNIT - 1)) / READ_UNIT) * READ_UNIT;
}

/* common subexpression elimination is off for load_selector_driver and
 * load_selector_bank */
#pragma opt_common_subs off
void load_selector_driver(const char *driver, const char *map)
{
    SoundTransferCallback callback;
    int size;
    SDMEMBLK block;
    int map_size;
    GdFile *file;
    unsigned bytes;
    void *driver_data, *map_data;

    file = gdFsOpen(driver, 0);
    if (file) {
        gdFsGetFileSize(file, &size);
        bytes = selector_read_size(size);
        driver_data = syMalloc(bytes);
        gdFsRead(file, bytes / READ_UNIT, driver_data);
        gdFsClose(file);
    } else {
        selector_finished = 1;
        return;
    }
    sdLibInit(0, 0, 0);
    sdMemBlkCreate(&block);
    callback = SOUND_TRANSFER_SYNC;
    sdMemBlkSetPrm(block, driver_data, size, callback, 0);
    sdDrvInit(block);
    file = gdFsOpen(map, 0);
    if (file) {
        gdFsGetFileSize(file, &map_size);
        bytes = selector_read_size(map_size);
        map_data = syMalloc(bytes);
        gdFsRead(file, bytes / READ_UNIT, map_data);
        sdMemBlkSetPrm(block, map_data, map_size, SOUND_TRANSFER_SYNC, 0);
        sdMultiUnitDownload(block);
        gdFsClose(file);
    } else {
        selector_finished = 1;
        return;
    }
    sdMemBlkDestroy(block);
    syFree(driver_data);
    syFree(map_data);
}

void load_selector_bank(const char *name, unsigned type, int bank)
{
    int size;
    SDMEMBLK block;
    GdFile *file;
    unsigned bytes;
    void *data;

    file = gdFsOpen(name, 0);
    if (file) {
        gdFsGetFileSize(file, &size);
        bytes = selector_read_size(size);
        data = syMalloc(bytes);
        gdFsRead(file, bytes / READ_UNIT, data);
        gdFsClose(file);
    } else {
        selector_finished = 1;
        return;
    }
    sdMemBlkCreate(&block);
    sdMemBlkSetPrm(block, data, size, SOUND_TRANSFER_SYNC, 0);
    sdBankDownload(block, type, bank);
    /* @bug block is never destroyed */
    syFree(data);
}
