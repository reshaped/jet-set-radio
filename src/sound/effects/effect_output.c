#include "motion/math.h"
#include "motion/angles.h"
#include "sound/effect_commands.h"

void mix_effect_command(EffectCommand *cmd)
{
    int high, low;
#ifdef NONMATCHING
    if (!cmd || !cmd->data || !cmd->data->info) {
        return;
    }
    if (effect_command_playing(cmd) <= 0 &&
        cmd->data->action != COMMAND_START) {
        return;
    }
#else
    if (!effect_command_playing(cmd) && cmd->data->action != COMMAND_START) {
        return;
    }
#endif
    measure_effect_position(cmd);
    high = effect_volume_max;
    low = effect_volume_min;
    attenuate_effect_bank(cmd, &high);
    if (high < low + 20) {
        high = low + 20;
    }
    if (cmd->data->info->range == -1.0F) {
        cmd->data->volume = high;
    } else if (cmd->data->current.distance >=
               cmd->data->info->range * (1.0F - cmd->data->info->far_margin)) {
        cmd->data->volume = low;
    } else if (cmd->data->current.distance <=
               cmd->data->info->range * cmd->data->info->near_ratio) {
        cmd->data->volume = high;
    } else {
        float far_margin = cmd->data->info->range * cmd->data->info->far_margin;
        float near_limit = cmd->data->info->range * cmd->data->info->near_ratio;
#ifdef NONMATCHING
        float denom = cmd->data->info->range - (near_limit + far_margin);
        float fraction = denom > 0.0F
                             ? (cmd->data->info->range -
                                cmd->data->current.distance - far_margin) /
                                   denom
                             : 0.0F;
#else
        float fraction = (cmd->data->info->range - cmd->data->current.distance -
                          far_margin) /
                         (cmd->data->info->range - (near_limit + far_margin));
#endif
        cmd->data->volume = low + (high - low) * fraction;
    }

    /* pan is 0 for a separation of 0 or of half a turn, straight ahead or
     * behind. it peaks at a quarter turn, 16384, to either side. the peak is
     * 15 for a stream and 127 for a shot or MIDI port */
    if (cmd->data->info->range == -1.0F) {
        cmd->data->pan = 0;
    } else if (cmd->data->current.separation > 0 &&
               cmd->data->current.separation < 0x4000) {
        if (cmd->data->info->format == FORMAT_STREAM && cmd->data->stream) {
            cmd->data->pan =
                cmd->data->current.pan_sign *
                (int)(cmd->data->current.separation * 15.0F / 16384.0F);
        } else {
            cmd->data->pan =
                cmd->data->current.pan_sign *
                (int)(cmd->data->current.separation * 127.0F / 16384.0F);
        }
    } else if (cmd->data->current.separation > 0x4000 &&
               cmd->data->current.separation < 0x8000L) {
        if (cmd->data->info->format == FORMAT_STREAM && cmd->data->stream) {
            cmd->data->pan = cmd->data->current.pan_sign *
                             (int)((32768.0F - cmd->data->current.separation) *
                                   15.0F / 16384.0F);
        } else {
            cmd->data->pan = cmd->data->current.pan_sign *
                             (int)((32768.0F - cmd->data->current.separation) *
                                   127.0F / 16384.0F);
        }
    } else if (cmd->data->current.separation == 0x4000L) {
        /* @bug the original gives a separation of exactly a quarter turn the
         * positive peak, whichever side the effect is on. the GCC port applies
         * pan_sign */
        if (cmd->data->info->format == FORMAT_STREAM && cmd->data->stream) {
#ifdef NONMATCHING
            cmd->data->pan = cmd->data->current.pan_sign * 15;
#else
            cmd->data->pan = 15;
#endif
        } else {
#ifdef NONMATCHING
            cmd->data->pan = cmd->data->current.pan_sign * 127;
#else
            cmd->data->pan = 127;
#endif
        }
    } else {
        /* @bug separation passes a half turn where the short way between angle
         * and the listener's crosses 0. there the effect gets no pan, however
         * far to the side it is */
        cmd->data->pan = 0;
    }
    center_effect_pan(cmd);
    cmd->data->pitch = 0;
    if (cmd->data->info->format == FORMAT_SHOT && cmd->data->shot) {
        sound_result =
            sdShotSetVol(cmd->data->shot->handle, cmd->data->volume, 0);
        sound_result = sdShotSetPan(cmd->data->shot->handle, cmd->data->pan, 0);
        sound_result = sdShotSetPitch(cmd->data->shot->handle,
                                      (signed char)cmd->data->pitch, 0);
    } else if (cmd->data->info->format == FORMAT_MIDI && cmd->data->midi) {
        sound_result =
            sdMidiSetVol(cmd->data->midi->handle, cmd->data->volume, 0);
        sound_result = sdMidiSetPan(cmd->data->midi->handle, cmd->data->pan, 0);
        sound_result = sdMidiSetPitch(cmd->data->midi->handle,
                                      (signed char)cmd->data->pitch, 0);
    } else if (cmd->data->info->format == FORMAT_STREAM && cmd->data->stream) {
        /* unlike mix_effect, this gives a stream the effects' ceiling, high,
         * whatever its distance */
        cmd->data->volume = high;
        set_stream_volume(cmd->data->stream, cmd->data->volume);
        set_stream_pan(cmd->data->stream, 0, cmd->data->pan);
        set_stream_pan(cmd->data->stream, 1, cmd->data->pan);
    }
}

void start_effect_command(EffectCommand *cmd)
{
    if (!cmd->data->info) {
        return;
    }
    if (cmd->data->info->format == FORMAT_SHOT && cmd->data->shot) {
        sound_result = sdShotStop(cmd->data->shot->handle);
        sound_result = sdShotPlay(cmd->data->shot->handle, cmd->data->port_bank,
                                  cmd->data->sound, 0);
    } else if (cmd->data->info->format == FORMAT_MIDI && cmd->data->midi) {
        sound_result = sdMidiStop(cmd->data->midi->handle);
        sound_result = sdMidiPlay(cmd->data->midi->handle, cmd->data->port_bank,
                                  cmd->data->sound, 0);
    } else if (cmd->data->info->format == FORMAT_STREAM && cmd->data->stream) {
        ADXT_Stop(cmd->data->stream->handle);
        ADXT_StartAfs(cmd->data->stream->handle, cmd->data->port_bank,
                      cmd->data->sound);
    }
}

void stop_effect_command(EffectCommand *cmd)
{
#ifdef NONMATCHING
    if (!cmd || !cmd->data || !cmd->data->info) {
        return;
    }
#endif
    if (cmd->data->info->format == FORMAT_SHOT && cmd->data->shot) {
        sound_result = sdShotStop(cmd->data->shot->handle);
    } else if (cmd->data->info->format == FORMAT_MIDI && cmd->data->midi) {
        sound_result = sdMidiStop(cmd->data->midi->handle);
        sound_result = sdMidiContinue(cmd->data->midi->handle);
    } else if (cmd->data->info->format == FORMAT_STREAM && cmd->data->stream) {
        ADXT_Stop(cmd->data->stream->handle);
        ADXT_Pause(cmd->data->stream->handle, 0);
    }
}

void idle_effect_command(EffectCommand *cmd)
{
}

int effect_command_playing(EffectCommand *cmd)
{
    PortStatus shot, midi;
    int playing, status;
    if (!cmd->data->info) {
        return -1;
    }
    /* every PlaybackInfo in the bank tables has an EffectFormat, so the
     * original needs no default. the GCC port returns -1 for any other */
    switch (cmd->data->info->format) {
    case FORMAT_SHOT:
#ifdef NONMATCHING
        if (!cmd->data->shot) {
            return 0;
        }
        shot.flags = 0;
        sound_result = sdShotGetStat(cmd->data->shot->handle, &shot);
        playing = (sound_result == 0 && (shot.flags & PORT_FLAG_PLAY)) ? 1 : 0;
#else
        sound_result = sdShotGetStat(cmd->data->shot->handle, &shot);
        if (shot.flags & PORT_FLAG_PLAY) {
            playing = 1;
        } else {
            playing = 0;
        }
#endif
        break;
    case FORMAT_MIDI:
#ifdef NONMATCHING
        if (!cmd->data->midi) {
            return 0;
        }
        midi.flags = 0;
        sound_result = sdMidiGetStat(cmd->data->midi->handle, &midi);
        playing = (sound_result == 0 && (midi.flags & PORT_FLAG_PLAY)) ? 1 : 0;
#else
        sound_result = sdMidiGetStat(cmd->data->midi->handle, &midi);
        if (midi.flags & PORT_FLAG_PLAY) {
            playing = 1;
        } else {
            playing = 0;
        }
#endif
        break;
    case FORMAT_STREAM:
#ifdef NONMATCHING
        if (!cmd->data->stream) {
            return 0;
        }
#endif
        status = ADXT_GetStat(cmd->data->stream->handle);
        if (status != ADX_STOPPED && status != ADX_ENDED) {
            playing = 1;
        } else {
            playing = 0;
        }
        break;
#ifdef NONMATCHING
    default:
        return -1;
#endif
    }
    return playing;
}

void measure_effect_position(EffectCommand *cmd)
{
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    cmd->data->current.delta.x =
        cmd->data->current.position.x - effects->listener.position.x;
    cmd->data->current.delta.y =
        cmd->data->current.position.y - effects->listener.position.y;
    cmd->data->current.delta.z =
        cmd->data->current.position.z - effects->listener.position.z;
    cmd->data->current.distance =
        njSqrt(cmd->data->current.delta.x * cmd->data->current.delta.x +
               cmd->data->current.delta.y * cmd->data->current.delta.y +
               cmd->data->current.delta.z * cmd->data->current.delta.z);
    cmd->data->current.horizontal =
        njSqrt(cmd->data->current.delta.x * cmd->data->current.delta.x +
               cmd->data->current.delta.z * cmd->data->current.delta.z);
    if ((cmd->data->current.angle = game_angle(
             cmd->data->current.delta.x, cmd->data->current.delta.z)) < 0) {
        cmd->data->current.angle += ANGLE_FULL_TURN;
    }
    cmd->data->current.separation =
        cmd->data->current.angle - effects->listener.angle;
    if (cmd->data->current.separation > 0) {
        cmd->data->current.pan_sign = -1;
    } else if (cmd->data->current.separation < 0) {
        cmd->data->current.pan_sign = 1;
        cmd->data->current.separation = -cmd->data->current.separation;
    } else {
        cmd->data->current.pan_sign = 0;
    }
}

void attenuate_effect_bank(EffectCommand *cmd, int *ceiling)
{
    switch (cmd->data->bank) {
    case BANK_STAGE_SHOT:
        switch (cmd->data->sound) {
        case 18:
            *ceiling -= 147;
            break;
        }
        break;
    case BANK_STAGE_MIDI:
        switch (cmd->data->sound) {
        case 4:
            *ceiling -= 147;
            break;
        }
        break;
    }
}

void center_effect_pan(EffectCommand *cmd)
{
    switch (cmd->data->bank) {
    case BANK_SKATER:
        switch (cmd->data->sound) {
        case SKATER_SPRAY_LOOP:
            cmd->data->pan = 0;
            break;
        }
        break;
    }
}
