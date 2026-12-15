#include "player/player_air.h"
#include "motion/angles.h"

/* the edge probe runs down the vertical through air_position, from world
 * height EDGE_PROBE_TOP to -EDGE_PROBE_TOP. PROBE_EDGE is its mask */
enum { PROBE_EDGE = 16 };
enum { EDGE_PROBE_TOP = 10000 };

#ifdef __MWERKS__
#pragma opt_common_subs off

/* make the third capsule sweep, after start_air_sweep and continue_air_sweep.
 * it is the NEXT_SWEEP that AIR_CONTACTS ends with, except that the offset of
 * secondary_hits[1] is loaded through R2 */
static inline void finish_air_sweep(Player *player, PlayerBounds *bounds,
                                    Vec3 *end)
{
    unsigned point = MEMBER_OFFSET(Player, contact_points[2]);
    enum { list_field = MEMBER_OFFSET(Player, secondary_hits[1]) };
    register unsigned list;

    push_int_argument(bounds->type);
    push_int_argument(player->task.id);
    /* clang-format off */
    asm {
        MOV.L list_field, R2
        MOV R2, list
    }
    /* clang-format on */
    push_int_argument((int)((char *)player + list));
    capsule_call()(player->capsules[2], &player->contact_points[2],
                   (Vec3 *)((char *)player + point), end,
                   player->stats->contact_radius);
    pop_capsule_arguments();
}
#endif

/* player_update_air registers these sweeps during a surface jump. only
 * they include the edge probe: the air, grind, ground and wall sweeps clear
 * edge_hits instead */
void register_player_surface_jump(Player *player, PlayerBounds *bounds)
{
    unsigned position_z, push_z, air;
    Vec3 c, b, a;
    Vec3 *p1, *p2;
    int mask;

    njPushMatrixEx();
    position_z = MEMBER_OFFSET(Player, position.z);
    push_z = MEMBER_OFFSET(Player, push.z);
    translate(player->position.x + player->push.x,
              player->position.y + player->push.y,
              *(float *)((char *)player + position_z) +
                  *(float *)((char *)player + push_z));
    rotate_y(player->wall_heading + ANGLE_HALF_TURN);
    AIR_STEP();
    njUnitRotPortion(0);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    TRANSFORM_POINT(a, bounds->first);
#ifdef __MWERKS__
    /* clang-format off */
    asm { .set noreorder }
/* clang-format on */
#endif
    air = MEMBER_OFFSET(Player, air_position);
#ifdef __MWERKS__
    /* clang-format off */
    asm { .set reorder }
/* clang-format on */
#endif
    transform_player_point((Vec3 *)((char *)player + air), 0, 0, 0);
    if (player->grind_ended) {
        mask = bounds->mask;
    } else {
        mask = bounds->mask | PROBE_RAIL;
    }
    {
        int previous = MEMBER_OFFSET(Player, previous_probe_position);
        REGISTER_SEGMENT(player->sweep_probe,
                         (Vec3 *)((char *)player + previous), AIR_LOCAL(a, 2),
                         &player->sweep_hits, player->task.id, mask);
    }

    SEGMENT_WITH_POP(pop_segment_arguments, player->extension_probe,
                     AIR_LOCAL(a, 2), &player->air_position,
                     &player->extension_hits, player->task.id, mask);
    player->previous_probe_position = a;
    TRANSFORM_POINT(a, bounds->upper);
    p1 = &b;
    TRANSFORM_POINT(b, bounds->lower);
    p2 = &c;
    TRANSFORM_POINT(c, bounds->extent);
#ifdef __MWERKS__
    start_air_sweep(player, bounds, &a);
    continue_air_sweep(player, bounds, &a, p1);
    player->contact_points[1] = b;
    finish_air_sweep(player, bounds, p2);
    player->contact_points[2] = c;
#else
    AIR_CONTACTS();
#endif

    a = player->air_position;
    a.y = EDGE_PROBE_TOP;
    b = player->air_position;
    mask = PROBE_EDGE;
    b.y = -EDGE_PROBE_TOP;
#ifdef __MWERKS__
    push_int_argument(mask);
    push_int_argument(player->task.id);
    {
        unsigned field = MEMBER_OFFSET(Player, edge_probe);
        register Player *owner;
        char *frame;
        Vec3 *start;
        Segment *probe;

        /* clang-format off */
        asm {
            .set noreorder
            MOV R11, R7
            MOV R7, owner
        }
        /* clang-format on */
        /* CodeWarrior doesn't count the two words just pushed, so its &b
         * is two words below b. a is the Vec3 under b, so frame is two
         * words below a, and start is &a */
        frame = (char *)(&b - 1);
        /* clang-format off */
        asm { .set reorder }
        /* clang-format on */
        probe = *(Segment **)((char *)player + field);
        start = (Vec3 *)(frame + 2 * sizeof(int));
        segment_call()(probe, start, p1, &owner->edge_hits);
    }
    pop_argument_pair();
#else
    register_segment(player->edge_probe, &a, p1, &player->edge_hits,
                     player->task.id, mask);
#endif
    njPopMatrixEx();
}
