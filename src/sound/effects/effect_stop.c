#pragma opt_common_subs off
#include "sound/playback.h"

void release_effect_port(SoundEffect *effect)
{
    int format = effect->info->format;
    if (format == FORMAT_SHOT && effect->shot) {
        sound_result = sdShotStop(effect->shot->handle);
        effect->shot->owner = 0;
        effect->shot = 0;
    } else if (format == FORMAT_MIDI && effect->midi) {
        sound_result = sdMidiStop(effect->midi->handle);
        sound_result = sdMidiContinue(effect->midi->handle);
        effect->midi->owner = 0;
        effect->midi = 0;
    } else if (format == FORMAT_STREAM && effect->stream) {
        ADXT_Stop(effect->stream->handle);
        ADXT_Pause(effect->stream->handle, 0);
        effect->stream->owner = 0;
        effect->stream = 0;
    }
}
