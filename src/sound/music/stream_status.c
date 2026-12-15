#include "sound/playback.h"
#include "sound/adx.h"
#include "sound/stream.h"

/* the loudest music and voice volumes set_sound_preset sets, those of
 * presets 8 to 16 */
enum { LOUDEST_MUSIC_VOLUME = -50, LOUDEST_VOICE_VOLUME = 0 };

void apply_stream_levels(SoundDriver *driver)
{
    int music, localized, fixed;
    switch (driver->music_group) {
    case MUSIC_GROUP_FIRST:
    case MUSIC_GROUP_SECOND:
    case MUSIC_GROUP_TRIAL:
    case MUSIC_GROUP_CORN:
    case MUSIC_GROUP_COMBO:
    case MUSIC_GROUP_GARAM:
    case MUSIC_GROUP_YOYO:
    case MUSIC_GROUP_SODA:
    case MUSIC_GROUP_GUM:
    case MUSIC_GROUP_CUBE:
    case MUSIC_GROUP_BIS:
    case MUSIC_GROUP_SUGAR:
    /* resolve_music_group sets none of the groups 16 to 24, 30 and 31 */
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case MUSIC_GROUP_RETRY:
    case MUSIC_GROUP_POTS:
    case MUSIC_GROUP_COMBO_AND_CUBE:
    case 30:
    case 31:
    case MUSIC_GROUP_JUKEBOX:
        music = music_volume;
        localized = localized_track_volume;
        fixed = fixed_track_volume;
        break;
    default:
        localized = LOUDEST_VOICE_VOLUME;
        fixed = LOUDEST_VOICE_VOLUME;
        music = LOUDEST_MUSIC_VOLUME;
        break;
    }
    switch (driver->mode) {
    case STREAM_LOCALIZED:
        set_stream_volume(driver->music_port, music);
        set_stream_volume(driver->voice_port, localized);
        break;
    case STREAM_FIXED:
        set_stream_volume(driver->music_port, music);
        set_stream_volume(driver->voice_port, fixed);
        break;
    case STREAM_OFF:
        set_stream_volume(driver->music_port, music);
        set_stream_volume(driver->voice_port, localized);
        break;
    }
}

void read_stream_state(StreamPort *port, StreamState *state)
{
    int count, sample, left, status;
    if (get_stream_time(port, &status, &count, &sample, &left)) {
        state->has_time_sample = 1;
        state->status = status;
        state->sample = sample;
        state->remaining = left;
        state->volume = ADXT_GetOutVol(port->handle);
        state->left_pan = ADXT_GetOutPan(port->handle, 0);
        state->right_pan = ADXT_GetOutPan(port->handle, 1);
    } else {
        /* @bug a null port leaves status uninitialized, and this arm stores
         * it */
        state->has_time_sample = 0;
        state->status = status;
        state->sample = 0;
        state->remaining = 0;
    }
}
