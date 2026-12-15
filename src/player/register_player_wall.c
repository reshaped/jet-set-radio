#include "player/player_surface.h"
#include "motion/angles.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void register_player_wall(Player *player, PlayerBounds *bounds)
{
    Vec3 c, b, a;
    Vec3 *p1, *p2;

    njPushMatrixEx();
    translate(player->position.x + player->collision_offset.x,
              player->position.y + player->collision_offset.y +
                  player->vertical_speed,
              player->position.z + player->collision_offset.z);
    rotate_y(player->angle + ANGLE_HALF_TURN);
    rotate_x(-player->air_tilt);
    translate(player->probe_delta.x, player->probe_delta.y,
              player->probe_delta.z);
    set_player_velocity(player, 0, 0, player->speed);
    translate(0, 0, player->speed);
    TRANSFORM_POINT(a, bounds->first);
    p1 = &b;
    TRANSFORM_POINT(b, bounds->second);
    transform_player_point(&player->air_position, 0, 0, 0);
    REGISTER_SEGMENT(player->sweep_probe, LOCAL_POINT(a, 0), p1,
                     &player->sweep_hits, player->task.id, bounds->mask);
    TRANSFORM_POINT(a, bounds->upper);
    TRANSFORM_POINT(*p1, bounds->lower);
    p2 = &c;
    TRANSFORM_POINT(c, bounds->extent);
    SURFACE_CONTACTS(wall_radius);

    player->previous_probe_position = c;
    player->edge_hits = 0;
    POP_SURFACE_MATRIX();
}
