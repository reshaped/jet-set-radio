#include "player/player_contact_motion.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "player/player.h"
#include "collision/contact.h"

int player_surface_pitch(SegmentHit *hit)
{
    return -game_angle(-hit->plane.normal.z, hit->plane.normal.y);
}

int player_surface_roll(SegmentHit *hit)
{
    return game_angle(-hit->plane.normal.x,
                      game_sqrt(hit->plane.normal.y * hit->plane.normal.y +
                                hit->plane.normal.z * hit->plane.normal.z));
}

int player_surface_slope(SegmentHit *hit)
{
    return game_angle(game_sqrt(hit->plane.normal.x * hit->plane.normal.x +
                                hit->plane.normal.z * hit->plane.normal.z),
                      hit->plane.normal.y);
}

int player_surface_angle(int angle, SegmentHit *hit)
{
    if (hit->plane.normal.x != 0 || hit->plane.normal.z != 0) {
        return game_angle(-hit->plane.normal.x, -hit->plane.normal.z);
    }
    return angle;
}

int player_projected_angle(Player *player, CapsuleHit *hit)
{
    Vec3 next, projection;
    next.x = hit->point.x + player->velocity.x;
    next.y = hit->point.y;
    next.z = hit->point.z + player->velocity.z;
    njDistanceP2PL(&next, &hit->plane, &projection);
    return game_angle(hit->point.x - projection.x, hit->point.z - projection.z);
}

int player_wall_angle(Player *player, CapsuleHit *hit)
{
    return game_angle(-hit->plane.normal.x, -hit->plane.normal.z);
}

int player_above_floor(Player *player)
{
    Vec3 delta;

    if (player->has_edge) {
        delta.x = player->edge.x - player->position.x;
        delta.y = 0;
        delta.z = player->edge.z - player->position.z;
        if (njInnerProduct(&delta, &player->edge_direction) < 0 &&
            player->position.y > player->floor_height) {
            return 1;
        }
        return 0;
    }
    return player->position.y > player->floor_height;
}
