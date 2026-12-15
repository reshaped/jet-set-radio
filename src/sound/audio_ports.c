#include "sound/resources.h"

/* the GCC port marks a pool open only if each of its ports opens. at the first
 * failure it closes the ones it opened. the original marks the pool open
 * whatever the library returns */
#ifdef NONMATCHING
static int open_ports(AudioPort *ports, int (*open_port)(SDHANDLE **),
                      int (*close_port)(SDHANDLE *))
{
    int i;
    for (i = 0; i < SOUND_PORT_COUNT; ++i) {
        ports[i].owner = 0;
        ports[i].handle = 0;
        sound_result = open_port(&ports[i].handle);
        if (sound_result) {
            while (i > 0) {
                --i;
                close_port(ports[i].handle);
                ports[i].handle = 0;
            }
            return 0;
        }
    }
    return 1;
}

void open_shot_ports(void)
{
    if (!shots_active) {
        shots_active = open_ports(shot_ports, sdShotOpenPort, sdShotClosePort);
    }
}

void open_midi_ports(void)
{
    if (!midi_active) {
        midi_active = open_ports(midi_ports, sdMidiOpenPort, sdMidiClosePort);
    }
}
#else

void open_shot_ports(void)
{
    int i;
    if (!shots_active) {
        for (i = 0; i < (long)SOUND_PORT_COUNT; ++i) {
            sound_result = sdShotOpenPort(&shot_ports[i].handle);
            shot_ports[i].owner = 0;
        }
        shots_active = 1;
    }
}

void open_midi_ports(void)
{
    int i;
    if (!midi_active) {
        for (i = 0; i < (long)SOUND_PORT_COUNT; ++i) {
            sound_result = sdMidiOpenPort(&midi_ports[i].handle);
            midi_ports[i].owner = 0;
        }
        midi_active = 1;
    }
}
#endif
