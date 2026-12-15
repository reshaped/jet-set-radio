#include "player/player_air.h"
#include "motion/angles.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void register_player_air(Player *player, PlayerBounds *bounds,
                         int vertical_step)
{
    Vec3 c, b, a;
    int mask;
    Vec3 *p1, *p2;

#ifndef JGR_PAL50
    (void)vertical_step;
#endif
    njPushMatrixEx();
    AIR_POSITION();
    rotate_y(player->angle + ANGLE_HALF_TURN);
    rotate_x(-player->air_tilt);
#ifdef JGR_PAL50
    translate(player->probe_delta.x, player->probe_delta.y,
              player->probe_delta.z);
    set_player_velocity(player, 0, player->vertical_speed, player->speed);
    /* b is the skater's origin after the vertical step alone, where a
     * SWEEP_VERTICAL_STEP sweep ends */
    translate(0, player->vertical_speed, 0);
    p1 = &b;
    transform_player_point(p1, 0, 0, 0);
    translate(0, 0, player->speed);
#else
    AIR_STEP();
#endif
    TRANSFORM_POINT(a, bounds->first);
    transform_player_point(&player->air_position, 0, 0, 0);
    if (player->grind_ended) {
        mask = bounds->mask;
    } else {
        mask = bounds->mask | PROBE_RAIL;
    }
#ifdef JGR_PAL50
    if (vertical_step) {
        SEGMENT_WITH_POP(pop_segment_arguments, player->sweep_probe,
                         &player->previous_probe_position, p1,
                         &player->sweep_hits, player->task.id, mask);
    } else {
        REGISTER_SEGMENT(player->sweep_probe, &player->previous_probe_position,
                         AIR_LOCAL(a, 2), &player->sweep_hits, player->task.id,
                         mask);
    }
#else
    {
        int previous = MEMBER_OFFSET(Player, previous_probe_position);
        REGISTER_SEGMENT(player->sweep_probe,
                         (Vec3 *)((char *)player + previous), AIR_LOCAL(a, 2),
                         &player->sweep_hits, player->task.id, mask);
    }
#endif

    SEGMENT_WITH_POP(pop_segment_arguments, player->extension_probe,
                     AIR_LOCAL(a, 2), &player->air_position,
                     &player->extension_hits, player->task.id, mask);
    player->previous_probe_position = a;
    TRANSFORM_POINT(a, bounds->upper);
#ifndef JGR_PAL50
    p1 = &b;
#endif
    TRANSFORM_POINT(*p1, bounds->lower);
    p2 = &c;
    TRANSFORM_POINT(c, bounds->extent);
#if defined(JGR_PAL50) && defined(__MWERKS__)
    /* the PAL50 original takes SURFACE_CONTACTS(contact_radius) written
     * out, its three capsule sweeps. the last copy reads c through a pointer
     * taken under .set noreorder */
    FIRST_SWEEP(contact_radius);
    player->contact_points[0] = a;
    NEXT_SWEEP(1, p1, contact_radius, 0);
    player->contact_points[1] = b;
    NEXT_SWEEP(2, p2, contact_radius, 1);
    {
        Vec3 *extent;
        /* clang-format off */
        asm { .set noreorder }
        extent = &c;
        asm { .set reorder }
        /* clang-format on */
        player->contact_points[2] = *extent;
    }
#else
    AIR_CONTACTS();
#endif
    player->edge_hits = 0;
    njPopMatrixEx();
}
