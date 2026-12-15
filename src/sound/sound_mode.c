#include "sound/driver.h"
#include "system/config.h"
#include "save/settings.h"
#include "sound/sound.h"

/* the master volumes for stereo and mono, at full and as lower_master_volume
 * lowers them */
enum {
    STEREO_VOLUME = 15,
    MONO_VOLUME = 14,
    LOWERED_STEREO_VOLUME = 11,
    LOWERED_MONO_VOLUME = 9
};

void set_sound_mode(int mode)
{
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    if (sound) {
        if (mode == SOUND_CONSOLE) {
            config_result = syCfgGetSoundMode(&mode);
        }
        if (mode == SOUND_MONO) {
            sound_result = sdSndSetPanMode(PAN_MONO);
            sound_result = sdSndSetMasterVol(MONO_VOLUME);
            syCfgSetSoundMode(SOUND_MONO);
            sound->pan_mode = PAN_MONO;
            sound->volume = MONO_VOLUME;
            game_settings.sound_mode = SOUND_MONO;
        } else if (mode == SOUND_STEREO) {
            sound_result = sdSndSetPanMode(PAN_STEREO);
            sound_result = sdSndSetMasterVol(STEREO_VOLUME);
            syCfgSetSoundMode(SOUND_STEREO);
            sound->pan_mode = PAN_STEREO;
            sound->volume = STEREO_VOLUME;
            game_settings.sound_mode = SOUND_STEREO;
        }
    }
}

void lower_master_volume(int lower)
{
    int mode;
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    if (sound) {
        config_result = syCfgGetSoundMode(&mode);
        if (lower == 1) {
            if (mode == SOUND_STEREO) {
                sound_result = sdSndSetMasterVol(LOWERED_STEREO_VOLUME);
                sound->volume = LOWERED_STEREO_VOLUME;
            } else if (mode == SOUND_MONO) {
                sound_result = sdSndSetMasterVol(LOWERED_MONO_VOLUME);
                sound->volume = LOWERED_MONO_VOLUME;
            }
            sound->disabled = 1;
        } else if (lower == 0) {
            if (mode == SOUND_STEREO) {
                sound_result = sdSndSetMasterVol(STEREO_VOLUME);
                /* @bug this records MONO_VOLUME where the master volume is
                 * STEREO_VOLUME. nothing reads sound->volume */
                sound->volume = MONO_VOLUME;
            } else if (mode == SOUND_MONO) {
                sound_result = sdSndSetMasterVol(MONO_VOLUME);
                sound->volume = MONO_VOLUME;
            }
            sound->disabled = 0;
        }
    }
}
