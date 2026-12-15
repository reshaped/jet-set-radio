#include "event/script_actor.h"
#include "event/script_sound.h"

void play_script_actor_bank_sound(int slot, int bank, int effect, int ticks)
{
    ScriptActor *actor = script_actor_at(slot);
    if (actor) {
        SoundEffect *sound = play_effect(EFFECT_CAMERA, &actor->task,
                                         &actor->position, bank, effect, -1);
        REPLACE_SCRIPT_SOUND(ScriptActor, actor, sound, ticks);
    }
}
