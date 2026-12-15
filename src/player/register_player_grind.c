#include "player/player_surface.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void register_player_grind(Player *player, PlayerBounds *bounds,
                           int reset_contact_points)
{
    Player *owner;
    PlayerBounds *row;
    Vec3 c, b, a;
    Vec3 *p1, *p2;

    njPushMatrixEx();
    GROUND_FRAME();
    set_player_velocity(player, 0, 0, player->speed);
    if (reset_contact_points) {
        TRANSFORM_POINT(player->contact_points[0], bounds->upper);
        TRANSFORM_POINT(player->contact_points[1], bounds->lower);
        TRANSFORM_POINT(player->contact_points[2], bounds->extent);
    }

    transform_player_point(&a, 0, 0, 0);
    a.x += bounds->first.x;
    a.y += bounds->first.y;
    a.z += bounds->first.z;
    translate(0, 0, player->speed);
    transform_player_point(&player->air_position, 0, 0, 0);
    /* the assignments to owner and row, here and below, change no value.
     * each term reads player or bounds, as the lines for c do */
    b.x = (owner = player)->air_position.x + (row = bounds)->first.x;
    b.y = (owner = player)->air_position.y + (row = bounds)->first.y;
    b.z = (owner = player)->air_position.z + (row = bounds)->first.z;
    c.x = player->air_position.x + bounds->second.x;
    c.y = player->air_position.y + bounds->second.y;
    c.z = player->air_position.z + bounds->second.z;
    p1 = &b;
    SEGMENT_WITH_POP(pop_segment_arguments, player->sweep_probe,
                     LOCAL_POINT(a, 0), p1, &player->sweep_hits,
                     player->task.id, (row = bounds)->mask);
    p2 = &c;
    REGISTER_SEGMENT(player->extension_probe, p1, p2, &player->extension_hits,
                     player->task.id, (row = bounds)->mask);

    TRANSFORM_POINT(a, bounds->upper);
    TRANSFORM_POINT(*p1, bounds->lower);
    TRANSFORM_POINT(*p2, bounds->extent);
    SURFACE_CONTACTS(contact_radius);

    player->previous_probe_position = c;
    player->edge_hits = 0;
    POP_SURFACE_MATRIX();
}
