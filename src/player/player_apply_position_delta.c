#include "player/player_contact_motion.h"
#include "player/player.h"

#ifdef __MWERKS__
#pragma opt_propagation off
#endif

#define MOVE_HEIGHT(owner, field)                                              \
    do {                                                                       \
        Player *dest = (owner);                                                \
        const float *dy = &(owner)->position_delta.y;                          \
        dest->field += *dy;                                                    \
    } while (0)

#define MOVE_POINT(owner, point)                                               \
    do {                                                                       \
        const float *delta;                                                    \
        delta = &(owner)->position_delta.x;                                    \
        (owner)->point.x += *delta;                                            \
        delta = &(owner)->position_delta.y;                                    \
        (owner)->point.y += *delta;                                            \
        delta = &(owner)->position_delta.z;                                    \
        (owner)->point.z += *delta;                                            \
    } while (0)

void player_apply_position_delta(Player *player)
{
    player->position.x += player->position_delta.x;
    player->position.y += player->position_delta.y;
    player->position.z += player->position_delta.z;

    MOVE_HEIGHT(player, wall_height);
    MOVE_HEIGHT(player, air_peak_y);
    MOVE_HEIGHT(player, floor_height);

    MOVE_POINT(player, contact_points[0]);
    MOVE_POINT(player, contact_points[1]);
    MOVE_POINT(player, contact_points[2]);
    MOVE_POINT(player, previous_probe_position);
    MOVE_POINT(player, wall_plane.point);
    MOVE_POINT(player, edge);
    MOVE_POINT(player, ground_plane.point);
    MOVE_POINT(player, previous_position);
}
