/* steps register_player_air and register_player_surface_jump share */
#ifndef JGR_PLAYER_AIR_H
#define JGR_PLAYER_AIR_H

#include "player/player_surface.h"

#define AIR_POSITION()                                                         \
    translate(player->position.x + player->push.x,                             \
              player->position.y + player->push.y,                             \
              player->position.z + player->push.z)

#define AIR_STEP()                                                             \
    translate(player->probe_delta.x, player->probe_delta.y,                    \
              player->probe_delta.z);                                          \
    set_player_velocity(player, 0, player->vertical_speed, player->speed);     \
    translate(0, player->vertical_speed, player->speed)

#ifdef __MWERKS__
/* AIR_LOCAL(vec, words) is local vec's address while the asm has arguments
 * pushed on the stack. words counts them, 2 for a segment call. CodeWarrior
 * addresses locals from R15 and doesn't see a push move it. this spelling adds
 * the pushed bytes back */
#define AIR_LOCAL(vec, words) ((Vec3 *)((char *)&(vec) + (words) * sizeof(int)))

/* make FIRST_SWEEP(contact_radius)'s sweep, toward *current. current is
 * addressed past a capsule call's three pushes, as AIR_LOCAL addresses a
 * local */
static inline void start_air_sweep(Player *player, PlayerBounds *bounds,
                                   Vec3 *current)
{
    unsigned point = MEMBER_OFFSET(Player, contact_points[0]);
    unsigned radius = MEMBER_OFFSET(HitStats, contact_radius);
    enum { list_field = MEMBER_OFFSET(Player, secondary_hits[0]) };
    register unsigned list;

    /* clang-format off */
    asm {
        .set noreorder
        MOV.L list_field, list
        .set reorder
    }
    /* clang-format on */
    push_int_argument(bounds->type);
    push_int_argument(player->task.id);
    push_int_argument((int)((char *)player + list));
    {
        register HitStats *stats;
        register Vec3 *prev, *end;
        register Player *owner = player;
        enum { stats_field = MEMBER_OFFSET(Player, stats) };
        /* clang-format off */
        asm {
            MOV.L stats_field, R0
            MOV.L @(R0,owner), stats
        }
        /* clang-format on */
        prev = (Vec3 *)((char *)player + point);
        end = (Vec3 *)((char *)current + 3 * sizeof(int));
        capsule_call()(player->capsules[0], prev, prev, end,
                       *(float *)((char *)stats + radius));
    }
    pop_capsule_arguments();
}

/* store *current to contact_points[0], then make NEXT_SWEEP(1, next,
 * contact_radius, 0)'s sweep. the point is stored a word at a time.
 * bounds->type's address and contact_points[1]'s offset are set up between
 * those stores, in the original's order */
static inline void continue_air_sweep(Player *player, PlayerBounds *bounds,
                                      Vec3 *current, Vec3 *next)
{
    typedef struct {
        unsigned x, y, z;
    } PointWords;
    register PointWords *dst, *src;
    register unsigned x, y, z;
    register unsigned point, *type;

    dst = (PointWords *)&player->contact_points[0];
    src = (PointWords *)current;
    x = src->x;
    y = src->y;
    type = &bounds->type;
    point = MEMBER_OFFSET(Player, contact_points[1]);
    dst->x = x;
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L y, @(4,dst)
        .set reorder
    }
    asm {
        MOV.L @(8,src), R3
        MOV R3, z
    }
    /* clang-format on */
    dst->z = z;
    push_int_argument(*type);
    push_int_argument(player->task.id);
    push_int_argument((int)&player->secondary_hits[0]);
    capsule_call()(player->capsules[1], &player->contact_points[1],
                   (Vec3 *)((char *)player + point), next,
                   player->stats->contact_radius);
    pop_capsule_arguments();
}

/* SURFACE_CONTACTS(contact_radius), with its first two sweeps made by
 * start_air_sweep and continue_air_sweep */
#define AIR_CONTACTS()                                                         \
    do {                                                                       \
        start_air_sweep(player, bounds, &a);                                   \
        continue_air_sweep(player, bounds, &a, p1);                            \
        player->contact_points[1] = b;                                         \
        NEXT_SWEEP(2, p2, contact_radius, 1);                                  \
        player->contact_points[2] = c;                                         \
    } while (0)
#else
#define AIR_LOCAL(vec, words) (&(vec))
#define AIR_CONTACTS() SURFACE_CONTACTS(contact_radius)
#endif

#endif
