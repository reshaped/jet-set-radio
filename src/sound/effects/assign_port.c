#pragma opt_common_subs off
#include "sound/effect_banks.h"

AudioPort *next_shot_3_4 = &shot_ports[3];
AudioPort *next_midi_1_2 = &midi_ports[1];
AudioPort *next_midi_3_4 = &midi_ports[3];
AudioPort *next_midi_5_6 = &midi_ports[5];
/* nothing reads next_stream */
StreamPort *next_stream = streams;

#define USE_PORT(field, port)                                                  \
    if ((port).owner)                                                          \
        displaced = (port).owner;                                              \
    effect->field = &(port);                                                   \
    (port).owner = effect

/* the effect takes the first free port of ports[index] and ports[index + 1],
 * and cursor names the other. with both taken, it takes cursor's port, and
 * cursor moves to the other. cursor moves even where that port's owner is
 * protected and keeps it */
#define USE_PAIR_PORT(field, ports, index, cursor)                             \
    if (!ports[index].owner) {                                                 \
        effect->field = &ports[index];                                         \
        ports[index].owner = effect;                                           \
        cursor = &ports[index + 1];                                            \
    } else if (!ports[index + 1].owner) {                                      \
        effect->field = &ports[index + 1];                                     \
        ports[index + 1].owner = effect;                                       \
        cursor = &ports[index];                                                \
    } else {                                                                   \
        displaced = cursor->owner;                                             \
        effect->field = cursor;                                                \
        cursor->owner = effect;                                                \
        if (cursor == &ports[index])                                           \
            cursor = &ports[index + 1];                                        \
        else if (cursor == &ports[index + 1])                                  \
            cursor = &ports[index];                                            \
    }

void assign_effect_port(SoundEffect *effect)
{
    SoundEffect *displaced = 0;
    if (!effect) {
        return;
    }
    switch (effect->info->group) {
    case PORT_SHOT_0:
        USE_PORT(shot, shot_ports[0]);
        break;
    case PORT_SHOT_1:
        USE_PORT(shot, shot_ports[1]);
        break;
    case PORT_SHOT_2:
        USE_PORT(shot, shot_ports[2]);
        break;
    case PORT_SHOT_3:
        USE_PORT(shot, shot_ports[3]);
        break;
    case PORT_SHOT_4:
        USE_PORT(shot, shot_ports[4]);
        break;
    case PORT_SHOT_5:
        USE_PORT(shot, shot_ports[5]);
        break;
    case PORT_SHOT_6:
        USE_PORT(shot, shot_ports[6]);
        break;
    case PORT_SHOT_7:
        USE_PORT(shot, shot_ports[7]);
        break;
    case PORT_SHOT_PAIR_3_4:
        USE_PAIR_PORT(shot, shot_ports, 3, next_shot_3_4);
        break;
    case PORT_MIDI_0:
        USE_PORT(midi, midi_ports[0]);
        break;
    case PORT_MIDI_3:
        USE_PORT(midi, midi_ports[3]);
        break;
    case PORT_MIDI_4:
        USE_PORT(midi, midi_ports[4]);
        break;
    case PORT_MIDI_5:
        USE_PORT(midi, midi_ports[5]);
        break;
    case PORT_MIDI_6:
        USE_PORT(midi, midi_ports[6]);
        break;
    case PORT_MIDI_7:
        USE_PORT(midi, midi_ports[7]);
        break;
    case PORT_MIDI_PAIR_1_2:
        USE_PAIR_PORT(midi, midi_ports, 1, next_midi_1_2);
        break;
    case PORT_MIDI_PAIR_3_4:
        USE_PAIR_PORT(midi, midi_ports, 3, next_midi_3_4);
        break;
    case PORT_MIDI_PAIR_5_6:
        USE_PAIR_PORT(midi, midi_ports, 5, next_midi_5_6);
        break;
    case PORT_STREAM_EFFECT:
        USE_PORT(stream, streams[STREAM_EFFECTS]);
        break;
    }

    if (displaced) {
        if (displaced->protect_port) {
            if (effect->shot) {
                effect->shot->owner = displaced;
                effect->shot = 0;
            } else if (effect->midi) {
                effect->midi->owner = displaced;
                effect->midi = 0;
            } else if (effect->stream) {
                effect->stream->owner = displaced;
                effect->stream = 0;
            }
        } else {
            if (effect->shot) {
                sdShotStop(displaced->shot->handle);
                displaced->shot = 0;
            } else if (effect->midi) {
                sdMidiStop(displaced->midi->handle);
                displaced->midi = 0;
            } else if (effect->stream) {
                ADXT_Stop(displaced->stream->handle);
                displaced->stream = 0;
            }
            /* @bug effect's auto_delete, not displaced's, decides whether
             * displaced is deleted. a displaced effect whose auto_delete is 0
             * can be deleted while its caller holds it. one whose auto_delete
             * is 1 can be left finished until its parent is deleted. the test
             * for nonzero adds nothing to the test for 1 */
            if (effect->info->auto_delete && effect->info->auto_delete == 1) {
                delete_task(&displaced->task);
            }
            displaced->playing = 0;
            displaced->interrupted = 1;
            displaced->finished = 1;
        }
    }
}
