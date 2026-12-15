#include "sound/stream.h"

void update_music_queue(SoundDriver *driver)
{
    switch (driver->music_mode) {
    case MUSIC_OFF:
        break;
    case MUSIC_ROLLING:
        if (driver->queued_tracks < MUSIC_LOOKAHEAD) {
            queue_next_clip(driver);
        }
        break;
    case MUSIC_LOOP:
    case MUSIC_FILENAME:
    case MUSIC_AFS:
    case MUSIC_FILENAME_ALT:
    case MUSIC_AFS_ALT:
        break;
    }
}

int queue_next_clip(SoundDriver *driver)
{
    int result = 0;
    int i;
    MusicClip *next = next_music_clip(driver);
    if (next) {
        queue_stream(driver->music_port, stream_file(music_files, next->file));
        driver->clip = next;
        result = 1;
        /* nothing reads tracks but the code that keeps it. while a start is
         * pending, the file takes the first empty slot. after the start, the
         * slots move down one before that, dropping tracks[0] */
        if (!driver->music_pending) {
            for (i = 0; i < (long)MUSIC_HISTORY - 1; ++i) {
                driver->tracks[i] = driver->tracks[i + 1];
            }
        }
        for (i = 0; i < (long)MUSIC_HISTORY; ++i) {
            if (driver->tracks[i] == -1) {
                driver->tracks[i] = next->file;
                break;
            }
        }
    }
    return result;
}

/* the length of MusicClip.next, the array of a clip's links */
#define CLIP_LINKS 1L

/* return the current clip's first link, which is null at a playlist's end.
 * nothing uses the count the loop makes */
MusicClip *next_music_clip(SoundDriver *driver)
{
    int count;
    int i;
    MusicClip **links;
    MusicClip *clip;
    clip = driver->clip;
    count = 0;
    links = clip->next;
    for (i = 0; i < CLIP_LINKS; ++i) {
        if (!*links) {
            break;
        }
        ++links;
        ++count;
    }
    return clip->next[0];
}
