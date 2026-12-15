#include "task/queue.h"
#include "sound/sound.h"

void update_sound_state(SoundTask *sound)
{
    sound->disabled = queue_disabled;
    if (sound->music_changed) {
        sound->state = SOUND_IDLE;
    }
    if (sound->group_changed) {
        sound->state = SOUND_IDLE;
    }
}
