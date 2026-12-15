#include "player/player_pose.h"
#include "player/player.h"
#include "collision/body_model.h"
#include "stages/stage_targets.h"

void destroy_player(Player *player)
{
    int i;
    free_segment(player->sweep_probe);
    free_segment(player->extension_probe);
    free_segment(player->edge_probe);
    free_segment(player->water_probe);
    free_capsule(player->capsules[0]);
    free_capsule(player->capsules[1]);
    free_capsule(player->capsules[2]);
    free_body(player->body);
    free_collision_group(player->collision_group);
    for (i = 0; i < 3L; ++i) {
        free_segment(player->ground_probes[i]);
    }
    for (i = 0; i < 3L; ++i) {
        free_segment(player->offset_probes[i]);
    }
    free_player_poses(player);
    if (player->stage_target) {
        free_if_nonnull(player->stage_target);
    }
}
