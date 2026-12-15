#include "sound/effect_banks.h"

void lookup_channel_effect(SoundEffect *effect)
{
    switch (effect->channel) {
    case CHANNEL_BOMB:
        effect->info = bank_sound(bomb_sounds, effect->sound);
        break;
    case CHANNEL_BENZ:
        effect->info = bank_sound(benz_sounds, effect->sound);
        break;
    case CHANNEL_FIRE:
        effect->info = bank_sound(fire_sounds, effect->sound);
        break;
    case CHANNEL_HELICOPTER:
        effect->info = bank_sound(helicopter_sounds, effect->sound);
        break;
    case CHANNEL_KARATE:
        effect->info = bank_sound(karate_sounds, effect->sound);
        break;
    case CHANNEL_RIOT_POLICE:
        effect->info = bank_sound(riot_police_sounds, effect->sound);
        break;
    case CHANNEL_FINAL:
        effect->info = bank_sound(final_sounds, effect->sound);
        break;
    case CHANNEL_LOVE_1:
    case CHANNEL_NOIZ_1:
    case CHANNEL_POISON_1:
        effect->info = bank_sound(effect_bank_8, effect->sound);
        break;
    case CHANNEL_LOVE_2:
    case CHANNEL_NOIZ_2:
    case CHANNEL_POISON_2:
        effect->info = bank_sound(effect_bank_9, effect->sound);
        break;
    case CHANNEL_LOVE_3:
    case CHANNEL_NOIZ_3:
    case CHANNEL_POISON_3:
        effect->info = bank_sound(effect_bank_10, effect->sound);
        break;
    case CHANNEL_ONISHIMA:
        effect->info = bank_sound(onishima_sounds, effect->sound);
        break;
    case CHANNEL_PATROL_CAR:
        effect->info = bank_sound(patrol_car_sounds, effect->sound);
        break;
    case CHANNEL_POLICE:
        effect->info = bank_sound(police_sounds, effect->sound);
        break;
    case CHANNEL_POLICE_BIKE:
        effect->info = bank_sound(police_bike_sounds, effect->sound);
        break;
    case CHANNEL_PARACHUTIST:
        effect->info = bank_sound(parachutist_sounds, effect->sound);
        break;
    case CHANNEL_ROCKET:
        effect->info = bank_sound(rocket_sounds, effect->sound);
        break;
    case CHANNEL_ROKKAKU_1:
        effect->info = bank_sound(rokkaku_1_sounds, effect->sound);
        break;
    case CHANNEL_ROKKAKU_2:
        effect->info = bank_sound(rokkaku_2_sounds, effect->sound);
        break;
    case CHANNEL_SNIPER:
        effect->info = bank_sound(sniper_sounds, effect->sound);
        break;
    case CHANNEL_TANK:
        effect->info = bank_sound(tank_sounds, effect->sound);
        break;
    case CHANNEL_ZAKO:
        effect->info = bank_sound(zako_sounds, effect->sound);
        break;
    case CHANNEL_TURBAN:
        effect->info = bank_sound(turban_sounds, effect->sound);
        break;
    case CHANNEL_DENKI:
        effect->info = bank_sound(denki_sounds, effect->sound);
        break;
    }
}
