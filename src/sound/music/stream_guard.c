#include "sound/stream.h"

int stream_allows_read(void)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    if (!driver) {
        return 1;
    }
    if (!driver->ignore_buffer_limit &&
        !stream_buffer_safe(driver->music_port)) {
        return 0;
    }
    return 1;
}
