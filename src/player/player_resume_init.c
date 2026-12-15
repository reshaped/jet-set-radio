#include "player/player_movement.h"
#include "player/player_hits.h"
#include "player/player.h"

#define RESUME_INITIALIZER(name, combo, action, lock)                          \
    void name(Player *player)                                                  \
    {                                                                          \
        combo(player);                                                         \
        player->motion = action;                                               \
        player->hit_lock = lock;                                               \
    }

RESUME_INITIALIZER(player_resume_reset_idle, reset_player_combo, ACTION_IDLE, 0)
RESUME_INITIALIZER(player_resume_finish_idle, finish_player_combo, ACTION_IDLE,
                   0)
RESUME_INITIALIZER(player_resume_land_hard, finish_player_combo,
                   ACTION_LAND_HARD, 1)
RESUME_INITIALIZER(player_resume_land_medium, finish_player_combo,
                   ACTION_LAND_MEDIUM, 1)
RESUME_INITIALIZER(player_resume_land_soft, finish_player_combo,
                   ACTION_LAND_SOFT, 1)

void player_resume_bump_left(Player *player)
{
    reset_player_combo(player);
    player->motion = ACTION_GROUND_BUMP_LEFT;
    player_hit_vibration_11(player);
    player->hit_lock = 1;
}

void player_resume_bump_right(Player *player)
{
    reset_player_combo(player);
    player->motion = ACTION_GROUND_BUMP_RIGHT;
    player_hit_vibration_11(player);
    player->hit_lock = 1;
}

RESUME_INITIALIZER(player_resume_reset_skate, reset_player_combo,
                   ACTION_SKATE_RESET, 0)
RESUME_INITIALIZER(player_resume_land_drop, finish_player_combo,
                   ACTION_LAND_DROP, 1)

void player_resume_land_brake(Player *player)
{
    player->finish_brake_motion = 1;
    player->braking = 1;
    player->turn_lockout = 0;
    player->acceleration = -player->speed / player->settings->stop_ticks;
    finish_player_combo(player);
    player->motion = ACTION_LAND_BRAKE;
}
