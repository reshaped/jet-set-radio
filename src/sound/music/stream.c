#include "sound/stream.h"

void select_music(int track)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);

    driver->music_id = track;
    resolve_music_group(driver);
    sound->previous_music_id = sound->music_id;
    sound->previous_music_group = sound->music_group;
    sound->music_id = driver->music_id;
    sound->music_group = driver->music_group;
    if (sound->previous_music_id != sound->music_id) {
        sound->music_changed = 1;
    }
    if (sound->previous_music_group != sound->music_group) {
        sound->group_changed = 1;
    }

    stop_stream_port(driver->music_port);
    reset_stream(&driver->music);
    if (track == MUSIC_STOP) {
        /* @bug a stop doesn't clear a pending start. start_music then reads
         * music_entries[MUSIC_STOP], before the array */
        driver->music_mode = MUSIC_OFF;
    } else {
        driver->music_pending = 1;
    }
}

#pragma opt_common_subs off
#pragma opt_propagation off
void select_localized_stream_track(int track)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    int stop = -1;
    if (track == stop) {
        stop_stream_port(driver->voice_port);
        reset_stream(&driver->voice);
        driver->mode = STREAM_OFF;
        driver->localized_state = TRACK_IDLE;
        driver->fixed_state = TRACK_IDLE;
    } else {
        pause_stream(driver->voice_port, 0);
        set_stream_wait(driver->voice_port, 0);
        reset_stream(&driver->voice);
        driver->localized_track = track;
        driver->mode = STREAM_LOCALIZED;
        driver->localized_state = TRACK_START;
        driver->fixed_state = TRACK_IDLE;
    }
}

void select_fixed_stream_track(int track)
{
    SoundDriver *driver = (SoundDriver *)find_task(SOUND_DRIVER_TASK);
    int stop = -1;
    if (track == stop) {
        stop_stream_port(driver->voice_port);
        reset_stream(&driver->voice);
        driver->mode = STREAM_OFF;
        driver->fixed_state = TRACK_IDLE;
        driver->localized_state = TRACK_IDLE;
    } else {
        pause_stream(driver->voice_port, 0);
        set_stream_wait(driver->voice_port, 0);
        reset_stream(&driver->voice);
        driver->fixed_track = track;
        driver->mode = STREAM_FIXED;
        driver->fixed_state = TRACK_START;
        driver->localized_state = TRACK_IDLE;
    }
}
