/* a copy of KEY_TRACK_FORMATS that nothing reads. key_formats, shadow_formats,
 * body_track_formats and group_track_formats hold the same table */
#include "motion/keyframes.h"

const int unused_track_formats[KEY_CHANNEL_COUNT] = KEY_TRACK_FORMATS;
