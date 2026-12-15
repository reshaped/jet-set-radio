#include "player/player.h"

#pragma aligndata8(player_settings)
HitSettings player_settings = {
#include "content/player_settings.inc"
};

static HitStats skaters[16] = {
#include "content/skater_settings.inc"
};

/* SKATER_STAND_IN takes Beat's stats */
HitStats *skater_settings[SKATER_COUNT] = {
    &skaters[SKATER_BEAT],        &skaters[SKATER_GUM],
    &skaters[SKATER_TAB],         &skaters[SKATER_COMBO],
    &skaters[SKATER_SLATE],       &skaters[SKATER_PIRANHA],
    &skaters[SKATER_CUBE],        &skaters[SKATER_MEW],
    &skaters[SKATER_YOYO],        &skaters[SKATER_GARAM],
    &skaters[SKATER_POISON_JAM],  &skaters[SKATER_LOVE_SHOCKERS],
    &skaters[SKATER_NOISE_TANKS], &skaters[SKATER_GOJI],
    &skaters[SKATER_POTS],        &skaters[SKATER_POISON_JAM_ALT],
    &skaters[SKATER_BEAT],
};
