#include "sound/playback.h"
#include "task/stage.h"

void acquire_effect_port(SoundEffect *effect)
{
    assign_effect_port(effect);
}

void apply_effect_disabled(SoundEffect *effect)
{
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    if (effects->disabled == 1) {
        if (effect->info->play_limit == -1) {
            stop_effect(effect);
        } else {
            stop_effect(effect);
            finish_effect(effect);
        }
        effect->disabled = 1;
    } else {
        effect->disabled = 0;
    }
}

int duck_stage5_effect(SoundEffect *effect)
{
    int handled = 0;
    switch (stage_group()) {
    case STAGE_GRIND_SQUARE:
        switch (effect->bank) {
        case BANK_STAGE_SHOT:
            switch (effect->sound) {
            case 47:
#ifdef NONMATCHING
                if (!effect->shot) {
                    break;
                }
#endif
                sdShotSetVol(effect->shot->handle, -60, 0);
                handled = 1;
                break;
            }
            break;
        }
        break;
    }
    return handled;
}

void restore_stage5_effect(SoundEffect *effect)
{
    switch (stage_group()) {
    case STAGE_GRIND_SQUARE:
        switch (effect->bank) {
        case BANK_STAGE_SHOT:
            switch (effect->sound) {
            case 47:
#ifdef NONMATCHING
                if (!effect->shot) {
                    break;
                }
#endif
                sdShotSetVol(effect->shot->handle, effect->volume, 0);
                break;
            }
            break;
        }
        break;
    }
}

void change_effect_source(SoundEffect *effect)
{
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    if (effects->change == LISTENER_TO_CAMERA) {
        if (!duck_stage5_effect(effect)) {
            if (effect->info->play_limit == -1) {
                stop_effect(effect);
            } else {
                stop_effect(effect);
                finish_effect(effect);
            }
        }
        effect->suspended = 1;
    } else if (effects->change == LISTENER_TO_PLAYER) {
        restore_stage5_effect(effect);
        effect->suspended = 0;
    }
}

#pragma opt_common_subs off
/* the effects task's pause stops the effect's port rather than pausing it */
void pause_effect(SoundEffect *effect)
{
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    if (effects->paused) {
        int format = effect->info->format;
        if (format == FORMAT_SHOT && effect->shot) {
            sound_result = sdShotStop(effect->shot->handle);
        } else if (format == FORMAT_MIDI && effect->midi) {
            sound_result = sdMidiStop(effect->midi->handle);
            sound_result = sdMidiContinue(effect->midi->handle);
        } else if (format == FORMAT_STREAM && effect->stream) {
            ADXT_Stop(effect->stream->handle);
            ADXT_Pause(effect->stream->handle, 0);
        }
    }
}

void start_effect_playback(SoundEffect *effect)
{
    int format = effect->info->format;
    if (format == FORMAT_SHOT && effect->shot) {
        sound_result = sdShotStop(effect->shot->handle);
        sound_result = sdShotPlay(effect->shot->handle, effect->port_bank,
                                  effect->sound, 0);
    } else if (format == FORMAT_MIDI && effect->midi) {
        sound_result = sdMidiStop(effect->midi->handle);
        sound_result = sdMidiPlay(effect->midi->handle, effect->port_bank,
                                  effect->sound, 0);
    } else if (format == FORMAT_STREAM && effect->stream) {
        ADXT_Stop(effect->stream->handle);
        ADXT_StartAfs(effect->stream->handle, effect->port_bank, effect->sound);
    }
#ifdef NONMATCHING
    else {
        return;
    }
#endif
    effect->playing = 1;
    effect->play_count++;
    effect->age = 0;
}
