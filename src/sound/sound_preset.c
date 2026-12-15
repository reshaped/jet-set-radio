#include "sound/sound.h"

/* levels holds PRESET_LEVELS volumes for each preset. they are
 * effect_volume_max and effect_volume_min, stream_effect_max, music_volume and
 * the voices' volume */
#define PRESET_LEVELS 5U

int current_preset, effect_volume_max, effect_volume_min, stream_effect_max;
int stream_effect_min, music_volume, localized_track_volume, fixed_track_volume;

void set_sound_preset(int preset)
{
    int levels[SOUND_PRESETS * PRESET_LEVELS] = {
        127,  -60,  0,    -999, -999, 127,  -60,  0,    -160, -110, 127,
        -60,  0,    -150, -100, 127,  -60,  0,    -140, -90,  127,  -60,
        0,    -130, -80,  127,  -60,  0,    -110, -60,  127,  -60,  0,
        -90,  -40,  127,  -60,  0,    -70,  -20,  127,  -60,  0,    -50,
        0,    -3,   -60,  -20,  -50,  0,    -8,   -60,  -40,  -50,  0,
        -13,  -60,  -60,  -50,  0,    -18,  -60,  -80,  -50,  0,    -23,
        -60,  -90,  -50,  0,    -28,  -60,  -100, -50,  0,    -33,  -60,
        -110, -50,  0,    -127, -127, -999, -50,  0,
    };
    SoundTask *sound = (SoundTask *)find_task(SOUND_TASK);
    if (sound) {
        unsigned offset;
#ifdef NONMATCHING
        if (preset < 0 || preset >= SOUND_PRESETS) {
            return;
        }
        sound->preset = preset;
        offset = (unsigned)preset * PRESET_LEVELS;
#else
        sound->preset = preset;
        /* (preset << 2) + preset is preset * PRESET_LEVELS */
        offset = (preset << 2) + (unsigned)preset;
#endif
        effect_volume_max = levels[offset];
        effect_volume_min = levels[offset + 1];
        stream_effect_max = levels[offset + 2];
        stream_effect_min = -280;
        music_volume = levels[offset + 3];
        localized_track_volume = levels[offset + 4];
        fixed_track_volume = levels[offset + 4];
        current_preset = preset;
    }
}
