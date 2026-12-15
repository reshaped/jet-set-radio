#include "event/script_model.h"
#include "event/script_sound.h"

void play_script_model_sound(int slot, int bank, int effect, int ticks)
{
    ScriptModel *item = script_model_at(slot);
    if (item) {
        SoundEffect *sound = play_effect(EFFECT_CAMERA, &item->task,
                                         &item->position, bank, effect, -1);
        REPLACE_SCRIPT_SOUND(ScriptModel, item, sound, ticks);
    }
}
