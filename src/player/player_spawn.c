#include "player/player.h"
#include "player/player_spawn.h"

void player_apply_spawn(PlayerSetup *setup, int set_body_angles)
{
    PlayerSpawn *spawn = setup->spawn;
    Player *player = (Player *)find_task(setup->task_id);
    if (player) {
        player_reset_spawn(player, spawn, set_body_angles);
        player_resume(player, RESUME_FINISH_IDLE);
    }
}
