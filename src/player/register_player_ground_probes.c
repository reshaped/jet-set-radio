#include "player/player_ground_frame.h"
#include "collision/segment_call.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif

/* run player_update_ground, which registers the ground sweeps, then drop
 * three probes onto ground_points. test_player_hit moves each point to its
 * probe's hit. it fits a plane through the points only when all three probes
 * hit */
void player_update_recovery_ground(Player *player)
{
    Vec3 c, b, a;
    Vec3 *p1, *p2;

    player_update_ground(player);
    njPushMatrixEx();
    GROUND_FRAME();
    translate(0, 0, player->speed);
    transform_player_point(&player->ground_points[0], 2.5F, -2, -2.5F);
    transform_player_point(&player->ground_points[1], -2.5F, -2, -2.5F);
    transform_player_point(&player->ground_points[2], 0, -2, 8);
    transform_player_point(&a, 2.5F, 3, -2.5F);
    p1 = &b;
    transform_player_point(p1, -2.5F, 3, -2.5F);
    p2 = &c;
    transform_player_point(p2, 0, 3, 8);
    REGISTER_SEGMENT(player->ground_probes[0], LOCAL_POINT(a, 0),
                     &player->ground_points[0], &player->ground_probe_hits[0],
                     player->task.id, PROBE_RECOVERY_FLOOR);
    REGISTER_SEGMENT(player->ground_probes[1], p1, &player->ground_points[1],
                     &player->ground_probe_hits[1], player->task.id,
                     PROBE_RECOVERY_FLOOR);
    REGISTER_SEGMENT(player->ground_probes[2], p2, &player->ground_points[2],
                     &player->ground_probe_hits[2], player->task.id,
                     PROBE_RECOVERY_FLOOR);
    njPopMatrixEx();
}
