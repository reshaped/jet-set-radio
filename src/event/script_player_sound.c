#include "event/script_player.h"
#include "event/script_effect_table.h"
#include "event/script_sound.h"

void play_script_player_sound(int id, int ticks)
{
    ScriptPlayer *player = script_player;
    if (player) {
        int bank = script_sound_bank(script_player_banks, id);
        SoundEffect *sound;
        if (bank == BANK_SKATER_VOICE) {
            id -= SCRIPT_SKATER_SOUNDS;
        }
        sound = play_effect(EFFECT_CAMERA, &player->task, &player->position,
                            bank, id, -1);
        REPLACE_SCRIPT_SOUND(ScriptPlayer, player, sound, ticks);
    }
}
