#include "player/player_hits.h"
#include "graffiti/graffiti_score.h"
#include "vmu/vibration.h"
#include "player/player_graffiti.h"

void player_hit_vibration_11(Player *player)
{
    if (!attract_playback && (player->flags & PLAYER_VIBRATION)) {
        start_vibration(11, 1);
    }
}

void player_hit_vibration_12(Player *player)
{
    if (!attract_playback && (player->flags & PLAYER_VIBRATION)) {
        start_vibration(12, 1);
    }
}

void player_hit_vibration_13(Player *player)
{
    if (!attract_playback && (player->flags & PLAYER_VIBRATION)) {
        start_vibration(13, 1);
    }
}

void vibrate_graffiti_miss(Player *player)
{
    if (!attract_playback && (player->flags & PLAYER_VIBRATION)) {
        start_vibration(14, 1);
    }
}
