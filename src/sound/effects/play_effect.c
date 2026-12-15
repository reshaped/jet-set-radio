#include "sound/playback.h"
#include "task/scene.h"

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    Task *scene = find_task(TASK_SCENE);
    SoundEffect *effect;
    int id;

    (void)position;
    if (type == EFFECT_DIRECT_MIDI) {
        sound_result = sdMidiStop(midi_ports[0].handle);
        sound_result = sdMidiSetVol(midi_ports[0].handle, PORT_VOLUME_MAX, 0);
        sound_result = sdMidiSetPan(midi_ports[0].handle, 0, 0);
        sound_result = sdMidiPlay(midi_ports[0].handle, 0, sound, 0);
        return 0;
    }
    if (type == EFFECT_DIRECT_SHOT) {
        sound_result = sdShotStop(shot_ports[0].handle);
        sound_result = sdShotSetVol(shot_ports[0].handle, PORT_VOLUME_MAX, 0);
        sound_result = sdShotSetPan(shot_ports[0].handle, 0, 0);
        sound_result = sdShotPlay(shot_ports[0].handle, 0, sound, 0);
        return 0;
    }
    if (bank == BANK_GARAGE_SKATER) {
        sound_result = sdShotStop(shot_ports[2].handle);
        sound_result = sdShotSetVol(shot_ports[2].handle, PORT_VOLUME_MAX, 0);
        sound_result = sdShotSetPan(shot_ports[2].handle, 0, 0);
        sound_result = sdShotPlay(shot_ports[2].handle, 1, sound, 0);
        return 0;
    }
    if (bank == BANK_GARAGE_CHALLENGE) {
        sound_result = sdShotStop(shot_ports[2].handle);
        sound_result = sdShotSetVol(shot_ports[2].handle, PORT_VOLUME_MAX, 0);
        sound_result = sdShotSetPan(shot_ports[2].handle, 0, 0);
        sound_result = sdShotPlay(shot_ports[2].handle, 2, sound, 0);
        return 0;
    }
    if (bank == BANK_SYSTEM) {
        sound_result = sdMidiStop(midi_ports[0].handle);
        sound_result = sdMidiSetVol(midi_ports[0].handle, effect_volume_max, 0);
        sound_result = sdMidiSetPan(midi_ports[0].handle, 0, 0);
        sound_result = sdMidiPlay(midi_ports[0].handle, 0, sound, 0);
        return 0;
    }

    id = find_free_task_id(TASK_SOUND_EFFECT_FIRST, TASK_SOUND_EFFECT_LAST);
    if (id == -1) {
        return 0;
    }
    if (!parent) {
        parent = scene;
    }
    effect = (SoundEffect *)create_task(
        parent, update_effect, draw_effect, init_effect, destroy_effect,
        sizeof(SoundEffect), id,
        TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
    if (!effect) {
        return 0;
    }
    effect->owner = parent;
    effect->type = type;
    effect->bank = bank;
    effect->id = id;
    effect->sound = sound;
    lookup_effect(effect);
    set_port_protection(effect);
    switch (type) {
    case EFFECT_POSITIONAL:
    case EFFECT_DIRECT_MIDI:
    case EFFECT_DIRECT_SHOT:
        break;
    case EFFECT_IGNORE_DISABLE:
        effect->ignore_disable = 1;
        break;
    case EFFECT_FULL_VOLUME:
        effect->ignore_disable = 1;
        effect->bypass_preset = 1;
        break;
    case EFFECT_CHANNEL:
        effect->channel = channel;
        lookup_channel_effect(effect);
        break;
    case EFFECT_CHANNEL_IGNORE_DISABLE:
        effect->ignore_disable = 1;
        effect->channel = channel;
        lookup_channel_effect(effect);
        break;
    case EFFECT_CAMERA:
        effect->task_camera_only = 1;
        break;
    case EFFECT_CAMERA_CHANNEL:
        effect->task_camera_only = 1;
        effect->channel = channel;
        lookup_channel_effect(effect);
        break;
    case EFFECT_ALWAYS:
        effect->ignore_source_and_disable = 1;
        effect->bypass_preset = 1;
        break;
    }
    if (effect->info->auto_delete == 0) {
        return effect;
    } else {
        return 0;
    }
}
