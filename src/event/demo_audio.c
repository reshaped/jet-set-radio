#include "sound/stream.h"
#include "event/demo_sequence.h"

void load_demo_track(int track)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);

    if (track == -1) {
        ADXT_Stop(driver->voice_port->handle);
    } else {
        select_fixed_stream_track(track);
        set_stream_wait(driver->voice_port, 1);
    }
}

int demo_track_ready(void)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    return stream_ready_to_play(driver->voice_port);
}

void start_demo_track(void)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    set_stream_wait(driver->voice_port, 0);
}
