#pragma opt_propagation off
#include "sound/stream.h"
#include "sound/music.h"
#include "sound/playback.h"

void reset_effect_ports(void)
{
    long i;
    set_effect_level(0);
    for (i = 0; i < SOUND_PORT_COUNT; ++i) {
        sound_result = sdShotStop(shot_ports[i].handle);
        sound_result = sdShotSetVol(shot_ports[i].handle, PORT_VOLUME_MAX, 0);
        sound_result = sdShotSetPan(shot_ports[i].handle, 0, 0);
    }
    for (i = 1; i < SOUND_PORT_COUNT; ++i) {
        sound_result = sdMidiStop(midi_ports[i].handle);
        sound_result = sdMidiSetVol(midi_ports[i].handle, PORT_VOLUME_MAX, 0);
        sound_result = sdMidiSetPan(midi_ports[i].handle, 0, 0);
        sound_result = sdMidiContinue(midi_ports[i].handle);
    }
    ADXT_Stop(streams[STREAM_EFFECTS].handle);
}

void reset_effects(void)
{
    reset_effect_ports();
    stop_music();
    select_localized_stream_track(-1);
}

void set_effect_level(int level)
{
    EffectsTask *task = (EffectsTask *)find_task(EFFECTS_TASK);
    long i;
    if (task) {
        for (i = 0; i < SOUND_PORT_COUNT; ++i) {
            sound_result = sdShotSetFxLev(shot_ports[i].handle, level);
        }
        for (i = 0; i < SOUND_PORT_COUNT; ++i) {
            if (i) {
                sound_result = sdMidiSetFxLev(midi_ports[i].handle, level);
            }
        }
        task->level = (signed char)level;
    }
}
