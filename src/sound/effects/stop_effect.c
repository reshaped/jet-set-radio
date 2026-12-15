#include "sound/playback.h"

void stop_effect(SoundEffect *effect)
{
    release_effect_port(effect);
    effect->playing = 0;
}
