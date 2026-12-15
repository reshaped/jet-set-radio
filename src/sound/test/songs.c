#include "sound/sound_test.h"

Song songs[19] = {
#include "content/songs.inc"
};

/* nothing reads song_count */
int song_count = sizeof(songs) / sizeof(songs[0]);
