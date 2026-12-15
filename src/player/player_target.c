#pragma opt_common_subs off
#include "player/player.h"
#include "stages/stage_targets.h"

/* player->target is the answer to the query the previous call queued.
 * queueing a query sets it to null. check_target_queries then points it at
 * an incomplete target whose bounds hold the queried position, if there is
 * one. target_group is written only when can_spray is 1 */
void update_player_spray_target(Player *player)
{
    if (player->target) {
        if (player->target->completed ||
            (player->target->object->group && !player->target->point_count &&
             player->target->spray_started) ||
            player->spray_count <= 0) {
            player->can_spray = 0;
        } else {
            player->can_spray = 1;
            player->target_group = player->target->object->group;
        }
    } else {
        player->can_spray = 0;
    }
    query_incomplete_target(&player->position, &player->target);
}
