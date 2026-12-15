#pragma opt_common_subs off
#include "sound/stream.h"

#ifdef __MWERKS__
/* CodeWarrior's arm spells music_entries[id].member by hand, as id * 12
 * bytes past entry 0's member. a MusicEntry is 12 bytes */
#define ENTRY_OFFSET(id) ((((id) << 1) + (unsigned)(id)) * 4)
#define ENTRY_FIELD(type, member, id)                                          \
    (*(type *)((char *)&music_entries[0].member + ENTRY_OFFSET(id)))
#else
#define ENTRY_FIELD(type, member, id) (music_entries[(id)].member)
#endif

void reset_playlist(SoundDriver *driver)
{
    int i;

    driver->clip = ENTRY_FIELD(MusicClip *, first, driver->music_id);
    for (i = 0; i < (long)MUSIC_HISTORY; ++i) {
        driver->tracks[i] = -1;
    }
    driver->tracks[0] = driver->clip->file;
    i = driver->music_id;
    driver->music_mode = ENTRY_FIELD(int, mode, i);
    driver->ignore_buffer_limit =
        ENTRY_FIELD(int, ignore_buffer_limit, driver->music_id);
}
