#include "event/script_model.h"
#include "event/script_effects.h"
#include "event/script_sound.h"
#include "event/script_effect_table.h"
#include "sound/effect_call.h"

void play_script_model_effect(int slot, int id, int ticks)
{
    ScriptModel *item = script_model_at(slot);
#ifdef NONMATCHING
    if ((unsigned)id >=
        sizeof(script_model_effects) / sizeof(script_model_effects[0])) {
        return;
    }
#endif
    if (item) {
        SoundEffect *sound;

        if (script_model_effects[id].bank < 0) {
            sound = play_script_enemy_sound(&item->task, &item->position,
                                            script_model_effects[id].effect);
        } else {
            START_EFFECT(sound, EFFECT_CAMERA, &item->task, &item->position,
                         script_model_effects[id].bank,
                         script_model_effects[id].effect);
        }

        {
            SoundEffect *replacement = sound;
            REPLACE_SCRIPT_SOUND(ScriptModel, item, replacement, ticks);
        }
    }
}
