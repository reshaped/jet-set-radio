#include "system/display.h"
#include "sound/driver.h"
#include "sound/adx.h"
#include "archives/gdrom.h"
#include "system/config.h"
#include "archives/buffers.h"
#include "sound/resources.h"

/* GDFS_DIRREC_SIZE counts bytes. The game reserves the directory in
 * words so that its records are aligned. */
enum { DIRECTORY_LIMIT = 512 };
#ifdef NONMATCHING
enum { DIRECTORY_WORDS = (20 + 44 * DIRECTORY_LIMIT) / sizeof(unsigned) };
#else
enum { DIRECTORY_WORDS = 16 + 44 * DIRECTORY_LIMIT };
#endif
GdDirectory *resource_dir;
unsigned dir_buffer[DIRECTORY_WORDS];
StreamPort streams[STREAM_PORT_COUNT];
AudioPort shot_ports[SOUND_PORT_COUNT], midi_ports[SOUND_PORT_COUNT];

/* the chip's 64 slots, as sdSysSetSlotMax divides them among the MIDI, one-shot
 * and stream ports */
enum { MIDI_SLOTS = 48, SHOT_SLOTS = 8, STREAM_SLOTS = 8 };

void init_resources(void)
{
    resource_dir = gdFsCreateDirhn(dir_buffer, DIRECTORY_LIMIT);
    config_result = gdFsLoadDir("\\JETRADIO", resource_dir);
    if (config_result) {
        resource_error();
    }
    config_result = gdFsLoadDir("\\JETRADIO", resource_dir);
    if (config_result) {
        resource_error();
    }
    config_result = gdFsChangeDir("\\JETRADIO");
    if (config_result) {
        resource_error();
    }
    syCfgInit(config_buffer);
    config_active = 1;
    CHECK_SOUND(sdLibInit(0, 0, 0));
    sound_active = 1;
    ADXT_Init();
    adx_active = 1;
    load_sound_driver("manatee.drv");
    load_sound_map("newmap.mlt");
    CHECK_SOUND(sdMemBlkSetTransferMode(SOUND_TRANSFER_DMA));
    njSetVSyncFunction(sound_vsync);
    gdFsEntryErrFuncAll(resource_read_error, 0);
    CHECK_SOUND(sdSysSetSlotMax(MIDI_SLOTS, SHOT_SLOTS, STREAM_SLOTS));
    open_stream_ports();
    open_shot_ports();
#ifdef NONMATCHING
    if (!shots_active) {
        resource_error();
        return;
    }
#endif
    open_midi_ports();
#ifdef NONMATCHING
    if (!midi_active) {
        resource_error();
    }
#endif
}

void free_resources(void)
{
    close_stream_ports();
    close_shot_ports();
    close_midi_ports();
    if (config_active) {
        syCfgExit();
        config_active = 0;
    }
    if (adx_active) {
        ADXT_Finish();
        adx_active = 0;
    }
    if (sound_active) {
        sdSysFinish();
        sound_active = 0;
    }
}
