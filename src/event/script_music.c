#include "sound/stream.h"

static int jukebox_music_id(int index)
{
    index = (int)((unsigned)index + MUSIC_JUKEBOX_FIRST);
    if (index < MUSIC_JUKEBOX_FALLBACK || index > MUSIC_JUKEBOX_LAST) {
        index = MUSIC_JUKEBOX_FALLBACK;
    }
    return index;
}

void select_jukebox_music(int index)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    if (sound) {
        int track = jukebox_music_id(index);
        if (track == MUSIC_JUKEBOX_FALLBACK) {
            track = MUSIC_GARAGE;
        }
        if (sound->music_id != track) {
            select_music(track);
        }
    }
}
