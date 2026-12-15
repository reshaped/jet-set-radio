#include "sound/stream.h"

static MusicClip clips[] = {
#include "content/music_clips.inc"
};

MusicEntry music_entries[MUSIC_ENTRY_COUNT] = {
#include "content/music_entries.inc"
};

/* a row for each Language. the US program has a seventh row, null, which no
 * Language indexes */
StreamFile *language_files[] = {
    japanese_files,
    localized_files,
    localized_files,
    localized_files,
    localized_files,
    localized_files,
#if !defined(JGR_EU) && !defined(JGR_JP)
    0,
#endif
};
