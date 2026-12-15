#include "timing.h"
#include "sound/playback.h"

void finish_effect(SoundEffect *effect)
{
    if (!effect->info->auto_delete) {
        effect->finished = 1;
    } else if (effect->info->auto_delete == 1) {
        delete_task(&effect->task);
    }
}

int effect_can_repeat(SoundEffect *effect)
{
    PlaybackInfo *info = effect->info;
    int result;
    if (effect->play_count < info->play_limit || info->play_limit == -1) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

#pragma opt_common_subs off

int poll_effect_status(SoundEffect *effect)
{
    PortStatus shot, midi;
    int status;
    unsigned flags;
    int format = effect->info->format;
    if (format == FORMAT_SHOT && effect->shot) {
        sound_result = sdShotGetStat(effect->shot->handle, &shot);
#ifdef NONMATCHING
        if (sound_result) {
            return PORT_READY;
        }
#endif
        if (shot.flags & PORT_FLAG_PLAY && effect->playing) {
            return PORT_PLAYING;
        }
        return PORT_READY;
    }
    if (format == FORMAT_MIDI && effect->midi) {
        sound_result = sdMidiGetStat(effect->midi->handle, &midi);
#ifdef NONMATCHING
        if (sound_result) {
            return PORT_READY;
        }
#endif
        flags = midi.flags;
        if (flags & PORT_FLAG_PAUSE && effect->playing) {
            return PORT_PAUSED;
        }
        if (flags & PORT_FLAG_PLAY && effect->playing) {
            return PORT_PLAYING;
        }
        /* a stage MIDI effect counts as playing after its port stops. one
         * with a play_limit of -1, which may start any number of times,
         * always does. any other does until its age passes 15 seconds */
        if (effect->bank == BANK_STAGE_MIDI && effect->playing) {
            if (effect->age <= 15.0F * GAME_TICKS_PER_SECOND ||
                effect->info->play_limit == -1) {
                return PORT_PLAYING;
            }
            return PORT_READY;
        }
        return PORT_READY;
    }
    if (format == FORMAT_STREAM && effect->stream) {
        status = ADXT_GetStat(effect->stream->handle);
        if (effect->disabled == 1 && effect->playing) {
            return PORT_PAUSED;
        }
        if (status != ADX_STOPPED && status != ADX_ENDED && effect->playing) {
            return PORT_PLAYING;
        }
        effect->playing = 0;
        return PORT_READY;
    }
    return PORT_UNASSIGNED;
}

#pragma opt_common_subs on

int effect_in_range(SoundEffect *effect)
{
    int result;
    if (effect->info->range == -1 ||
        effect->current.distance <= effect->info->range) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}
