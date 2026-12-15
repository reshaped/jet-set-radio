#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "archives/gdrom.h"
#include "sound/resources.h"

int game_initialized, tray_open;
struct GDS_FS_HANDLE {
    int size, poll;
};
/* the driver fills one sector exactly. the original's read of the driver
 * file still asks for two sectors, and the port's for one */
static GdFile driver = {GD_SECTOR_BYTES, 0}, map = {377, 0}, *opened;
static int loads, allocated, vsync, finish, exits, mapped;
static int streams_open, shots_open, midi_open, destroyed;
static struct SDS_MEMBLK {
    GdFile *file;
} transfer;
static struct _adx_talk {
    int sectors;
} decoders[STREAM_PORT_COUNT];
static SDHANDLE shots[SOUND_PORT_COUNT], midi[SOUND_PORT_COUNT];
static void *directory;
static int fail_port = -1, fail_size, fail_read, closed;

GdDirectory *gdFsCreateDirhn(void *buffer, int entries)
{
    assert(entries == 512);
    directory = buffer;
    return buffer;
}

int gdFsLoadDir(const char *name, GdDirectory *dir)
{
    assert(dir == directory && !strcmp(name, "\\JETRADIO"));
    ++loads;
    return 0;
}

int gdFsChangeDir(const char *name)
{
    assert(loads == 2 && !strcmp(name, "\\JETRADIO"));
    return 0;
}

GdFile *gdFsOpen(const char *name, GdDirectory *record)
{
    assert(!record);
    if (!strcmp(name, "manatee.drv")) {
        opened = &driver;
    } else {
        assert(!strcmp(name, "newmap.mlt"));
        opened = &map;
    }
    return opened;
}

int gdFsGetFileSize(GdFile *file, int *size)
{
    if (fail_size) {
        return 0;
    }
    *size = file->size;
    return 1;
}

void *syMalloc(unsigned size)
{
#ifdef NONMATCHING
    assert(size == GD_SECTOR_BYTES);
#else
    assert(size == (opened == &driver ? 2 * GD_SECTOR_BYTES : GD_SECTOR_BYTES));
#endif
    allocated++;
    return malloc(size);
}

void syFree(void *ptr)
{
    free(ptr);
    allocated--;
}

int gdFsRead(GdFile *file, int count, void *address)
{
    assert(file == opened && count == 1 && address);
    return fail_read;
}

int gdFsReqRd32(GdFile *file, int count, void *address)
{
    assert(count == (file == &driver ? 2 : 1) && address);
    return 0;
}

int gdFsGetStat(GdFile *file)
{
    const int states[] = {GD_REQUEST_IDLE, GD_REQUEST_READ,
                          GD_REQUEST_COMPLETE};
    assert(file == opened && opened->poll < 3);
    return states[opened->poll++];
}

void gdFsClose(GdFile *file)
{
#ifndef NONMATCHING
    assert(file->poll == 3);
#endif
    ++closed;
}
void gdFsEntryErrFuncAll(void (*cb)(void *, int), void *arg)
{
    assert(cb == resource_read_error && !arg);
}

int sdMemBlkCreate(SDMEMBLK *block)
{
    transfer.file = opened;
    *block = &transfer;
    return 0;
}
int sdMemBlkSetPrm(SDMEMBLK block, const void *data, int size,
                   SoundTransferCallback callback, const void *arg)
{
    assert(block->file == opened && data && size == opened->size);
    assert(callback == SOUND_TRANSFER_SYNC && !arg);
    return 0;
}

int sdDrvInit(SDMEMBLK block)
{
    assert(block->file == &driver);
    return 0;
}
int sdMemBlkDestroy(SDMEMBLK block)
{
    assert(block->file == &driver);
    return 0;
}
int sdMultiUnitDownload(SDMEMBLK block)
{
    assert(block->file == &map);
    mapped++;
    return 0;
}
int syCfgInit(void *work)
{
    assert(work);
    return 0;
}
int syCfgExit(void)
{
    assert(config_active);
    return 0;
}
int sdLibInit(void *work, int blocks, int commands)
{
    assert(config_active && !work && !blocks && !commands);
    return 0;
}

int sdMemBlkSetTransferMode(int mode)
{
    assert(mode == 1);
    return 0;
}
int sdSysServer(void)
{
    vsync++;
    return 0;
}
void njSetVSyncFunction(void (*cb)(void))
{
    cb();
}
int sdSysSetSlotMax(int midi, int shot, int stream)
{
    assert(midi == 48 && shot == 8 && stream == 8);
    return 0;
}

void ADXT_Init(void)
{
    assert(sound_active);
}
ADXT ADXT_Create(int channels, void *work, int size)
{
    int sizes[] = {0x518c4, 0x390c4, 0x1c884};
    assert(adx_active && work && channels == 2 && streams_open < 3);
    assert(size == sizes[streams_open]);
    return &decoders[streams_open++];
}

void ADXT_SetReloadSct(ADXT handle, int count)
{
    int sectors[] = {130, 91, 45};
    assert(handle == &decoders[streams_open - 1] &&
           sectors[streams_open - 1] == count);
    handle->sectors = count;
}

void ADXT_SetAutoRcvr(ADXT handle, int mode)
{
    assert(handle->sectors > 0 && mode == 2);
}
void ADXT_Stop(ADXT handle)
{
    assert(handle == &decoders[destroyed]);
}
void ADXT_Destroy(ADXT handle)
{
    assert(handle == &decoders[destroyed]);
    ++destroyed;
}
int sdShotOpenPort(SDSHOT *port)
{
    if (shots_open == fail_port) {
        return -8;
    }
    *port = &shots[shots_open++];
    return 0;
}
int sdMidiOpenPort(SDMIDI *port)
{
    if (midi_open == fail_port) {
        return -8;
    }
    *port = &midi[midi_open++];
    return 0;
}
int sdShotStop(SDSHOT handle)
{
    assert(handle);
    return 0;
}
int sdShotClosePort(SDSHOT handle)
{
    assert(handle);
    --shots_open;
    return 0;
}
int sdMidiStop(SDMIDI handle)
{
    assert(handle);
    return 0;
}
int sdMidiClosePort(SDMIDI handle)
{
    assert(handle);
    --midi_open;
    return 0;
}
void ADXT_Finish(void)
{
    assert(destroyed == 3 && !config_active);
}
int sdSysFinish(void)
{
    assert(!adx_active);
    return 0;
}
void game_finish(void)
{
    finish++;
}
void syBtExit(void)
{
    exits++;
}

int main(void)
{
#ifdef NONMATCHING
    int size;
    fail_size = 1;
    assert(!read_resource("manatee.drv", &size));
    assert(!allocated && closed == 1);
    fail_size = 0;
    fail_read = -2;
    assert(!read_resource("manatee.drv", &size));
    assert(!allocated && closed == 2 && file_result == -2);
    fail_read = 0;
    fail_port = 3;
    open_shot_ports();
    assert(sound_result == -8 && !shots_open && !shots_active);
    assert(!shot_ports[0].handle && !shot_ports[2].handle);
    open_midi_ports();
    assert(sound_result == -8 && !midi_open && !midi_active);
    assert(!midi_ports[0].handle && !midi_ports[2].handle);
    fail_port = -1;
#endif
    init_resources();
    assert(vsync && !finish && !exits && !allocated && mapped == 1);
    open_stream_ports();
    open_shot_ports();
    open_midi_ports();
    assert(streams_open == 3 && shots_open == 8 && midi_open == 8);
    free_resources();
    free_resources();
    assert(!shots_open && !midi_open && !sound_active && destroyed == 3);
    resource_read_error(0, -1);
    assert(!tray_open);
    game_initialized = 1;
    resource_read_error(0, -23);
    assert(tray_open && !finish && !exits);
    game_initialized = tray_open = 0;
    resource_read_error(0, -33);
    assert(tray_open && finish == 1 && exits == 1);
    return 0;
}
