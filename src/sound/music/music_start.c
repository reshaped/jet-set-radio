#pragma opt_common_subs off
#include "sound/stream.h"

/* a rolling playlist starts with up to MUSIC_LOOKAHEAD clips queued.
 * update_music_queue queues one more on each update that finds fewer */
void start_music(SoundDriver *driver)
{
    int i;
    stop_stream_port(driver->music_port);
    reset_playlist(driver);
    switch (driver->music_mode) {
    case MUSIC_ROLLING:
        queue_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file));
        for (i = 0; i < (long)MUSIC_LOOKAHEAD - 1; ++i) {
            queue_next_clip(driver);
        }
        set_stream_queue_loop(driver->music_port, 0);
        start_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file),
                     STREAM_QUEUE);
        break;
    case MUSIC_LOOP:
        driver->tracks[1] = driver->tracks[0];
        queue_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file));
        while (queue_next_clip(driver)) {
        }
        set_stream_queue_loop(driver->music_port, 1);
        start_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file),
                     STREAM_QUEUE);
        break;
    case MUSIC_FILENAME:
        start_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file),
                     STREAM_FILENAME);
        break;
    case MUSIC_AFS:
        start_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file), STREAM_AFS);
        break;
    case MUSIC_FILENAME_ALT:
        start_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file),
                     STREAM_FILENAME);
        break;
    case MUSIC_AFS_ALT:
        start_stream(driver->music_port,
                     stream_file(music_files, driver->clip->file), STREAM_AFS);
        break;
    }
    driver->music_pending = 0;
}
