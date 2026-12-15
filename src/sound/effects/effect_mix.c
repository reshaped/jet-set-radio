#include "system/member_offset.h"
#include "motion/angles.h"
#include "sound/playback.h"

/* effect->field, read as type through its byte offset cast to offset_type */
#define EFFECT_FIELD(field, type, offset_type)                                 \
    (*(type *)((char *)effect + (offset_type)MEMBER_OFFSET(SoundEffect, field)))

#pragma opt_propagation off
void mix_effect(SoundEffect *source)
{
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    SoundEffect *effect = source;
    PlaybackInfo *info;
    int high, low, stream_high, stream_low;

    if (effects->source == LISTENER_PLAYER && !effect->bypass_preset) {
        high = effect_volume_max;
        low = effect_volume_min;
        stream_high = stream_effect_max;
        stream_low = stream_effect_min;
    } else {
        /* with any other listener source, or with bypass_preset set, the
         * bounds are those SOUND_PRESET_CENTER sets */
        high = 127;
        low = -60;
        stream_high = 0;
        stream_low = -280;
    }
    adjust_effect_volume(effect, &high);

    if (effect->info->range == -1.0F || effects->source == LISTENER_NONE) {
        if (effect->info->format == FORMAT_STREAM && effect->stream) {
            effect->volume = stream_high;
        } else {
            effect->volume = high;
        }
    } else if (effect->current.distance >=
               effect->info->range * (1.0F - effect->info->far_margin)) {
        if (effect->info->format == FORMAT_STREAM && effect->stream) {
            effect->volume = stream_low;
        } else {
            effect->volume = low;
        }
    } else if (effect->current.distance <=
               effect->info->range * effect->info->near_ratio) {
        if (effect->info->format == FORMAT_STREAM && effect->stream) {
            effect->volume = stream_high;
        } else {
            effect->volume = high;
        }
    } else {
        float far_margin = effect->info->range * effect->info->far_margin;
        float near_limit = effect->info->range * effect->info->near_ratio;
#ifdef NONMATCHING
        float denom = effect->info->range - (near_limit + far_margin);
        float fraction = denom > 0.0F
                             ? (effect->info->range - effect->current.distance -
                                far_margin) /
                                   denom
                             : 0.0F;
#else
        float fraction =
            (effect->info->range - effect->current.distance - far_margin) /
            (effect->info->range - (near_limit + far_margin));
#endif
        if (effect->info->format == FORMAT_STREAM && effect->stream) {
            effect->volume = stream_low + (stream_high - stream_low) * fraction;
        } else {
            effect->volume = low + (high - low) * fraction;
        }
    }

    /* pan is 0 for a separation of 0 or of half a turn, straight ahead or
     * behind. it peaks at a quarter turn, 16384, to either side. the peak is
     * 15 for a stream and 127 for a shot or MIDI port */
    info = EFFECT_FIELD(info, PlaybackInfo *, unsigned);
    if (info->range == -1.0F || effects->source == LISTENER_NONE) {
        effect->pan = 0;
    } else if (effect->current.separation > 0 &&
               effect->current.separation < 0x4000) {
        if (info->format == FORMAT_STREAM && effect->stream) {
            effect->pan = effect->current.pan_sign *
                          (int)(effect->current.separation * 15.0F / 16384.0F);
        } else {
            effect->pan = effect->current.pan_sign *
                          (int)(effect->current.separation * 127.0F / 16384.0F);
        }
    } else if (effect->current.separation > 0x4000 &&
               EFFECT_FIELD(current.separation, int, unsigned) < 0x8000L) {
        if (info->format == FORMAT_STREAM && effect->stream) {
            effect->pan = effect->current.pan_sign *
                          (int)((32768.0F - effect->current.separation) *
                                15.0F / 16384.0F);
        } else {
            effect->pan = effect->current.pan_sign *
                          (int)((32768.0F - effect->current.separation) *
                                127.0F / 16384.0F);
        }
    } else if (EFFECT_FIELD(current.separation, int, int) == 0x4000L) {
        /* @bug the original gives a separation of exactly a quarter turn the
         * positive peak, whichever side the effect is on. the GCC port applies
         * pan_sign */
        if (info->format == FORMAT_STREAM && effect->stream) {
#ifdef NONMATCHING
            effect->pan = effect->current.pan_sign * 15;
#else
            effect->pan = 15;
#endif
        } else {
#ifdef NONMATCHING
            effect->pan = effect->current.pan_sign * 127;
#else
            effect->pan = 127;
#endif
        }
    } else {
        /* @bug separation passes a half turn where the short way between angle
         * and the listener's crosses 0. there the effect gets no pan, however
         * far to the side it is */
        effect->pan = 0;
    }
    adjust_effect_pan(effect);
    effect->pitch = 0;

    if (EFFECT_FIELD(info, PlaybackInfo *, int)->format == FORMAT_SHOT &&
        effect->shot) {
        sound_result = sdShotSetVol(effect->shot->handle, effect->volume, 0);
        sound_result = sdShotSetPan(
            EFFECT_FIELD(shot, AudioPort *, unsigned)->handle, effect->pan, 0);
        sound_result =
            sdShotSetPitch(EFFECT_FIELD(shot, AudioPort *, int)->handle,
                           (signed char)effect->pitch, 0);
    } else if (EFFECT_FIELD(info, PlaybackInfo *, int)->format == FORMAT_MIDI &&
               effect->midi) {
        sound_result = sdMidiSetVol(effect->midi->handle, effect->volume, 0);
        sound_result = sdMidiSetPan(
            EFFECT_FIELD(midi, AudioPort *, unsigned)->handle, effect->pan, 0);
        sound_result =
            sdMidiSetPitch(EFFECT_FIELD(midi, AudioPort *, int)->handle,
                           (signed char)effect->pitch, 0);
    } else if (EFFECT_FIELD(info, PlaybackInfo *, int)->format ==
                   FORMAT_STREAM &&
               effect->stream) {
        set_stream_volume(effect->stream, effect->volume);
        set_stream_pan(EFFECT_FIELD(stream, StreamPort *, unsigned), 0,
                       effect->pan);
        set_stream_pan(EFFECT_FIELD(stream, StreamPort *, int), 1, effect->pan);
    }
    effect->age++;
}
