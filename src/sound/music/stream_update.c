#pragma opt_common_subs off
#include "sound/stream.h"
#include "game.h"

void update_localized_stream(SoundDriver *driver)
{
    switch (driver->localized_state) {
    case TRACK_IDLE:
        break;
    case TRACK_START:
        stop_stream_port(driver->voice_port);
        start_stream(
            driver->voice_port,
            stream_file(language_files[language], driver->localized_track),
            STREAM_AFS);
        driver->localized_state = TRACK_PLAY;
        break;
    case TRACK_PLAY:
        if (driver->voice.has_time_sample &&
            driver->voice.status == ADX_ENDED) {
            stop_stream_port(driver->voice_port);
            driver->localized_state = TRACK_RELEASE;
        } else if (driver->disabled || driver->paused) {
            pause_stream(driver->voice_port, 1);
        } else {
            pause_stream(driver->voice_port, 0);
        }
        break;
    case TRACK_RELEASE:
        reset_stream(&driver->voice);
        driver->mode = STREAM_OFF;
        driver->localized_state = TRACK_IDLE;
        break;
    }
}

void update_fixed_stream(SoundDriver *driver)
{
    switch (driver->fixed_state) {
    case TRACK_IDLE:
        break;
    case TRACK_START:
        stop_stream_port(driver->voice_port);
        start_stream(driver->voice_port,
                     stream_file(stream_files, driver->fixed_track),
                     STREAM_AFS);
        driver->fixed_state = TRACK_PLAY;
        break;
    case TRACK_PLAY:
        if (driver->voice.has_time_sample &&
            driver->voice.status == ADX_ENDED) {
            stop_stream_port(driver->voice_port);
            driver->fixed_state = TRACK_RELEASE;
        } else if (driver->disabled || driver->paused) {
            pause_stream(driver->voice_port, 1);
        } else {
            pause_stream(driver->voice_port, 0);
        }
        break;
    case TRACK_RELEASE:
        reset_stream(&driver->voice);
        driver->mode = STREAM_OFF;
        driver->fixed_state = TRACK_IDLE;
        break;
    }
}
