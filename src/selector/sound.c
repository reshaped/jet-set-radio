#include "selector.h"
#include "sound/playback.h"

#define FULL_VOLUME 127

void play_selector_sound(SDMIDI port, int bank, int sound, int priority)
{
    sdMidiStop(port);
    sdMidiSetVol(port, FULL_VOLUME, 0);
    sdMidiSetPan(port, 0, 0);
    sdMidiPlay(port, bank, sound, priority);
}
