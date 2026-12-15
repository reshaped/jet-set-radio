#ifndef JGR_AUDIO_RESOURCES_H
#define JGR_AUDIO_RESOURCES_H

#include "sound/driver.h"
#include "sound/effects.h"

/* each is 1 while its service or port pool is open. free_resources closes only
 * those that are */
extern int config_active, sound_active, adx_active;
extern int streams_active, shots_active, midi_active;

/* read_resource's last GD-ROM result. the original sets it from gdFsGetFileSize
 * and never reads it. the GCC port sets it from gdFsRead */
extern int file_result;

/* init_resources starts the console settings, the sound library, ADX and the
 * driver, and opens every port. the sound tasks use those ports, so it runs
 * first. a failed directory or sound library call ends the game through
 * resource_error. free_resources closes what is open */
void init_resources(void);
void free_resources(void);

/* read the file named name, in the current directory, into a buffer from
 * syMalloc in whole sectors. it sets *size to the file's length in bytes. the
 * caller frees the buffer with syFree. it returns null if syMalloc fails. a
 * failed read ends the game in the original. the GCC port returns null
 * instead */
void *read_resource(const char *name, int *size);

/* sdDrvInit clears sound memory, so the driver goes in before its memory map.
 * without its file load_sound_driver ends the game, and load_sound_map sets
 * tray_open */
void load_sound_driver(const char *name);
void load_sound_map(const char *name);

/* each opens or closes a whole pool, and sets or clears its flag. opening an
 * open pool, or closing a closed one, does nothing */
void open_stream_ports(void);
void open_shot_ports(void);
void open_midi_ports(void);
void close_stream_ports(void);
void close_shot_ports(void);
void close_midi_ports(void);

/* call sdSysServer. init_resources makes it Ninja's vertical blank callback,
 * so the driver is served whether or not the tasks run */
void sound_vsync(void);

/* resource_read_error is the GD-ROM error callback. an open tray or a unit
 * attention sets tray_open, and while game_initialized is 0 also ends the game.
 * it ignores any other error. main sets game_initialized once game_init
 * returns. resource_error calls game_finish, then syBtExit, which returns to
 * the boot ROM's menu */
void resource_read_error(void *arg, int code);
void resource_error(void);

#define CHECK_SOUND(call)                                                      \
    do {                                                                       \
        if ((sound_result = (call)) != 0)                                      \
            resource_error();                                                  \
    } while (0)

/* return 1 once *block's transfer has finished, and 0 before. sound_result
 * gets sdMemBlkGetStat's result. the original tests the status even when that
 * call fails, and returns no value for a null block */
int sound_transfer_finished(SDMEMBLK *block);

#endif
