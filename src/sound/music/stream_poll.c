#pragma opt_common_subs off
#include "sound/adx.h"
#include "task/queue.h"
#include "sound/stream.h"

void poll_streams(SoundDriver *driver)
{
    if (driver->music_port) {
        driver->queued_tracks = ADXT_GetNumStm(driver->music_port->handle);
    }
    read_stream_state(driver->music_port, &driver->music);
    read_stream_state(driver->voice_port, &driver->voice);
    /* nothing reads previous_disabled or previous_paused */
    driver->previous_disabled = driver->disabled;
    driver->disabled = queue_disabled;
    driver->previous_paused = driver->paused;
    driver->paused = queue_paused;
}
