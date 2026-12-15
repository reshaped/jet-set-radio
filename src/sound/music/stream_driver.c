#include "sound/stream.h"

void update_sound_driver(SoundDriver *driver)
{
    advance_stream_timer(driver);
    adjust_stream_timer(driver);
    apply_stream_levels(driver);
    poll_streams(driver);
    if (driver->music_pending) {
        start_music(driver);
    } else {
        switch (driver->mode) {
        case STREAM_LOCALIZED:
            update_localized_stream(driver);
            update_music_queue(driver);
            break;
        case STREAM_FIXED:
            update_fixed_stream(driver);
            update_music_queue(driver);
            break;
        case STREAM_OFF:
            update_music_queue(driver);
            break;
        }
    }
}

void draw_sound_driver(Task *task)
{
}

void init_sound_driver(SoundDriver *driver, int track)
{
    int i;
    driver->music_id = track;
    driver->area_mix = MIX_UNSET;
    driver->music_port = &streams[0];
    driver->voice_port = &streams[1];
    reset_stream(&driver->music);
    reset_stream(&driver->voice);
    driver->mode = STREAM_OFF;
    driver->music_mode = MUSIC_OFF;
    driver->localized_state = TRACK_IDLE;
    driver->fixed_state = TRACK_IDLE;
    for (i = 0; i < (long)MUSIC_HISTORY; ++i) {
        driver->tracks[i] = -1;
    }
    if (track != (long)MUSIC_STOP) {
        driver->music_pending = 1;
    }
#ifdef NONMATCHING
    else {
        /* the port clears the flag. the original relies on
         * create_task_with_arg, which zeroes a new task */
        driver->music_pending = 0;
    }
#endif
}

void destroy_sound_driver(SoundDriver *driver)
{
    stop_stream_port(driver->music_port);
    stop_stream_port(driver->voice_port);
}
