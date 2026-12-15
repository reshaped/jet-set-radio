#include "player/player_surface.h"

#ifdef __MWERKS__
#pragma optimize_for_size off
#pragma opt_common_subs off
#pragma opt_propagation off

/* a's address at a segment call. from R15 up, the stack then holds the
 * pushed task ID and mask, p2, impulse and a */
#define GROUND_LOCAL(a)                                                        \
    segment_local(2 * sizeof(int) + sizeof(Vec3 *) + sizeof(Vec3))

#define ADVANCE_PROBE()                                                        \
    do {                                                                       \
        ++i;                                                                   \
        vector_offset += sizeof(Vec3);                                         \
        cursor += sizeof(Hit *);                                               \
        pointer_offset += sizeof(Segment *);                                   \
    } while (0)
#else
#define GROUND_LOCAL(a) (&(a))
#define ADVANCE_PROBE()                                                        \
    do {                                                                       \
        ++i;                                                                   \
        vector_offset += sizeof(Vec3);                                         \
    } while (0)
#endif

void register_player_ground(Player *player, PlayerBounds *bounds)
{
    Vec3 c, b, a;
    Vec3 impulse;
    int i;
    unsigned vector_offset;
    Vec3 *p1;
#ifdef __MWERKS__
    char *cursor;
    unsigned pointer_offset;
#endif
    Vec3 *p2;

    njPushMatrixEx();
    njPushMatrixEx();
    rotate_y(player->impulse_angle);
    impulse.x = 0;
    impulse.y = 0;
    impulse.z = -player->impulse_speed;
    transform_vector(&impulse, &impulse);
    njPopMatrixEx();
    translate(impulse.x, impulse.y, impulse.z);

    GROUND_FRAME();
    TRANSFORM_POINT(a, bounds->first);
    set_player_velocity(player, 0, 0, player->speed);
    translate(0, 0, player->speed);
    p1 = &b;
    TRANSFORM_POINT(*p1, bounds->first);
    p2 = &c;
    TRANSFORM_POINT(*p2, bounds->second);
    transform_player_point(&player->air_position, 0, 0, 0);
    REGISTER_SEGMENT(player->sweep_probe, GROUND_LOCAL(a), p1,
                     &player->sweep_hits, player->task.id, bounds->mask);
#ifdef __MWERKS__
    {
        register Vec3 *last;
        Segment *probe;

        push_int_argument(bounds->mask);
        push_int_argument(player->task.id);
        probe = player->extension_probe;
        /* last is p2, read from its stack slot past the two words pushed */
        /* clang-format off */
        asm { MOV.L @(8,R15), last }
        /* clang-format on */
        segment_call()(probe, p1, last, &player->extension_hits);
        pop_argument_pair();
    }
#else
    register_segment(player->extension_probe, p1, p2, &player->extension_hits,
                     player->task.id, bounds->mask);
#endif

    if (has_contact_tag(player->primary_tag, hit_tag_12)) {
        if (player->speed < 0) {
            player->probe_offsets[0] = player_probe_offsets[1][0];
            player->probe_offsets[1] = player_probe_offsets[1][1];
            player->probe_offsets[2] = player_probe_offsets[1][2];
        } else {
            player->probe_offsets[0] = player_probe_offsets[0][0];
            player->probe_offsets[1] = player_probe_offsets[0][1];
            player->probe_offsets[2] = player_probe_offsets[0][2];
        }
        i = 0;
        if (i < 3) {
            unsigned z_field, y_field, x_field;

            /* i * sizeof(Vec3), by vec_at's arithmetic */
            vector_offset = i << 1;
            vector_offset += i;
            vector_offset *= sizeof(float);
#ifdef __MWERKS__
            pointer_offset = i * sizeof(Segment *);
            cursor = (char *)player + pointer_offset;
#endif
            z_field = MEMBER_OFFSET(Player, probe_offsets[0].z);
            y_field = MEMBER_OFFSET(Player, probe_offsets[0].y);
            x_field = MEMBER_OFFSET(Player, probe_offsets[0].x);
            do {
                transform_player_point(
                    &a,
                    *(float *)((char *)player + x_field + vector_offset) +
                        bounds->first.x,
                    *(float *)((char *)player + y_field + vector_offset) +
                        bounds->first.y,
                    *(float *)((char *)player + z_field + vector_offset) +
                        bounds->first.z);
                transform_player_point(
                    p1,
                    *(float *)((char *)player + x_field + vector_offset) +
                        bounds->second.x,
                    *(float *)((char *)player + y_field + vector_offset) +
                        bounds->second.y,
                    *(float *)((char *)player + z_field + vector_offset) +
                        bounds->second.z);
#ifdef __MWERKS__
                {
                    enum { field = MEMBER_OFFSET(Player, offset_probes[0]) };
                    register unsigned probes;

                    push_int_argument(bounds->mask);
                    push_int_argument(player->task.id);
                    /* clang-format off */
                    asm {
                        MOV.L field, R2
                        MOV R2, probes
                    }
                    /* clang-format on */
                    segment_call()(
                        *(Segment **)((char *)player + probes + pointer_offset),
                        GROUND_LOCAL(a), p1,
                        (Hit **)(cursor +
                                 MEMBER_OFFSET(Player, offset_hits[0])));
                    pop_argument_pair();
                }
#else
                register_segment(player->offset_probes[i], &a, p1,
                                 &player->offset_hits[i], player->task.id,
                                 bounds->mask);
#endif
                ADVANCE_PROBE();
            } while (i < 3);
        }
    } else {
        player->offset_hits[0] = 0;
        player->offset_hits[1] = 0;
        player->offset_hits[2] = 0;
    }

    TRANSFORM_POINT(a, bounds->upper);
    TRANSFORM_POINT(*p1, bounds->lower);
    TRANSFORM_POINT(*p2, bounds->extent);
#ifdef __MWERKS__
    {
        unsigned point = MEMBER_OFFSET(Player, contact_points[0]);
        unsigned list = MEMBER_OFFSET(Player, secondary_hits[0]);
        push_int_argument(bounds->type);
        push_int_argument(player->task.id);
        push_int_argument((int)((char *)player + list));
        /* CodeWarrior doesn't count the three words pushed, so its &b is
         * three words below b. three words are one Vec3, so this passes &a */
        capsule_call()(player->capsules[0], &player->contact_points[0],
                       (Vec3 *)((char *)player + point), &b,
                       player->stats->contact_radius);
        pop_capsule_arguments();
    }
    {
        typedef struct {
            unsigned x, y, z;
        } PointWords;
        register PointWords *in, *dst;
        register unsigned x, y, z;
        unsigned dest;
        unsigned *type, point;

        dest = MEMBER_OFFSET(Player, contact_points[0]);
        dst = (PointWords *)((char *)player + dest);
        in = (PointWords *)&a;
        x = in->x;
        y = in->y;
        type = &bounds->type;
        dst->x = x;
        point = MEMBER_OFFSET(Player, contact_points[1]);
        /* clang-format off */
        asm { .set noreorder }
        /* clang-format on */
        dst->y = y;
        /* clang-format off */
        asm {
            .set reorder
            MOV.L @(8,in), R2
            MOV R2, z
        }
        /* clang-format on */
        dst->z = z;

        push_int_argument(*type);
        push_int_argument(player->task.id);
        push_int_argument((int)&player->secondary_hits[0]);
        capsule_call()(player->capsules[1], &player->contact_points[1],
                       (Vec3 *)((char *)player + point), p1,
                       player->stats->contact_radius);
        pop_capsule_arguments();
        player->contact_points[1] = b;
    }
    {
        unsigned point = MEMBER_OFFSET(Player, contact_points[2]);

        push_int_argument(bounds->type);
        push_int_argument(player->task.id);
        push_int_argument((int)&player->secondary_hits[1]);
        {
            register Vec3 *extent;
            CapsuleCall fn = capsule_call();
            float *radius;
            Capsule *capsule;

            /* extent is p2, read from its stack slot past the three words
             * pushed */
            /* clang-format off */
            asm { MOV.L @(12,R15), extent }
            /* clang-format on */
            radius = &player->stats->contact_radius;
            capsule = player->capsules[2];
            fn(capsule, &player->contact_points[2],
               (Vec3 *)((char *)player + point), extent, *radius);
        }
        pop_capsule_arguments();
        player->contact_points[2] = c;
    }
#else
    SURFACE_CONTACTS(contact_radius);
#endif
    player->previous_probe_position = c;
    player->edge_hits = 0;
    njPopMatrixEx();

    if (player->impulse_speed > 0) {
        player->impulse_speed -= player->impulse_decay;
    }
    if (player->impulse_speed < 0) {
        player->impulse_speed = 0;
    }
}
