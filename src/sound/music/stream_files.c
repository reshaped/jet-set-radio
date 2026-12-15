#include "sound/stream.h"

StreamFile music_files[] = {
#include "content/music_files.inc"
};

StreamFile japanese_files[127] = {
#include "content/japanese_files.inc"
};

StreamFile localized_files[37] = {
#include "content/localized_files.inc"
};

StreamFile stream_files[184] = {
#include "content/stream_files.inc"
};
