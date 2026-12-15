#include "event/script_partner.h"
#include "event/script_effect_table.h"
#include "event/script_sound.h"

void play_script_partner_sound(int id, int ticks)
{
    ScriptPartner *partner = script_partner;
    if (partner) {
        int bank = script_sound_bank(script_partner_banks, id);
        SoundEffect *sound;
        if (bank == BANK_PLAYBACK_VOICE) {
            id -= SCRIPT_SKATER_SOUNDS;
        }
        sound = play_effect(EFFECT_CAMERA, &partner->task, &partner->position,
                            bank, id, -1);
        REPLACE_SCRIPT_SOUND(ScriptPartner, partner, sound, ticks);
    }
}
