#include "enemy/enemy_sound.h"

int enemy_sound_channels[ENEMY_SOUND_CHANNELS] = {
#include "content/enemy_sound_channels.inc"
};

EnemySoundSelector enemy_sound_selectors[ENEMY_SOUND_SELECTORS] = {
    select_police_sound,
    select_riot_police_sound,
    select_pack_sound,
    select_killer_sound,
    select_riot_police_wide_sound,
    select_bomb_sound,
    select_guard_sound,
    select_parachutist_sound,
    select_rocket_sound,
    select_fire_squad_sound,
    0,
    0,
    0,
    0,
    0,
    0,
    select_beam_sound,
    select_onishima_sound,
    0,
    0,
    0,
    select_turban_sound,
    select_denki_sound,
    select_bomb_sound,
    select_rocket_sound,
    select_fire_squad_sound,
    select_vehicle_sound,
    select_riot_police_wide_sound,
    select_parachutist_vehicle_sound,
    select_killer_vehicle_sound,
    0,
};
