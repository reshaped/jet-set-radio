/* the GCC port clears each closed port's handle and owner, which the original
 * keeps */
#include "sound/resources.h"
#include "sound/playback.h"

void close_shot_ports(void)
{
    int i;
    if (shots_active) {
        for (i = 0; i < (long)SOUND_PORT_COUNT; ++i) {
            sound_result = sdShotStop(shot_ports[i].handle);
            sound_result = sdShotClosePort(shot_ports[i].handle);
#ifdef NONMATCHING
            shot_ports[i].handle = 0;
            shot_ports[i].owner = 0;
#endif
        }
        shots_active = 0;
    }
}

void close_midi_ports(void)
{
    int i;
    if (midi_active) {
        for (i = 0; i < (long)SOUND_PORT_COUNT; ++i) {
            sound_result = sdMidiStop(midi_ports[i].handle);
            sound_result = sdMidiClosePort(midi_ports[i].handle);
#ifdef NONMATCHING
            midi_ports[i].handle = 0;
            midi_ports[i].owner = 0;
#endif
        }
        midi_active = 0;
    }
}
