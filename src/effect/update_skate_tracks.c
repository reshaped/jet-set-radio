#include "timing.h"
#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_loop_invariants off
#pragma opt_unroll_loops off
#endif
#include "effect/skate_tracks.h"
#include "system/member_offset.h"

/* the update reaches SkateTracks' arrays by byte offsets from the task.
 * POSITION_BASE(field) is field's address as a char pointer. the port adds
 * field's offset to skates, since the offsets run on past field */
#ifdef __MWERKS__
#define POSITION_BASE(field) ((char *)&skates->field)
#else
#define POSITION_BASE(field)                                                   \
    ((char *)skates + MEMBER_OFFSET(SkateTracks, field))
#endif

/* set axis of skate i's vertex j to that of vertex j - 1 plus position_delta's.
 * cursor is j * sizeof(Vec3) */
#define ADVANCE_AXIS(axis)                                                     \
    do {                                                                       \
        char *base;                                                            \
        unsigned offset;                                                       \
        float *dst;                                                            \
        float prior, delta;                                                    \
        dst = (float *)((base = POSITION_BASE(positions[0][0].axis)) +         \
                        i * (int)sizeof(skates->positions[0]) + cursor);       \
        prior = *(float *)((char *)skates +                                    \
                           (offset = MEMBER_OFFSET(SkateTracks,                \
                                                   positions[0][0].axis) -     \
                                     sizeof(Vec3)) +                           \
                           i * (int)sizeof(skates->positions[0]) + cursor);    \
        *dst = prior + (delta = *(float *)((char *)player + d##axis));         \
    } while (0)

/* ROW(type, offset, width) is row i of a type[2][width] array at byte offset
 * in the task. LAST_ALPHA takes its row from alpha[0][1], so it is
 * alpha[i][count[i] * 2 + 1] */
#ifdef __MWERKS__
#define ROW(type, offset, width)                                               \
    ((type(*)[width])((char *)skates + (offset)))[i]
#else
#define ROW(type, offset, width)                                               \
    ((type *)((char *)skates + (offset) + i * (width) * sizeof(type)))
#endif
#define CORNER(offset, vertex) ROW(Vec3, offset, 4)[vertex]
#define COUNT_AT(i) ((unsigned *)((char *)skates + count_offset))[i]
#define FIRST_ALPHA ROW(unsigned, alpha_offset, TRACK_VERTICES)[0]
#define LAST_ALPHA ROW(unsigned, second_alpha, TRACK_VERTICES)[COUNT_AT(i) * 2]

enum {
    PLAYER_EFFECT_ID_END = TASK_PLAYER_EFFECT_LAST + 1,
    PLAYER_EFFECT_ID_COUNT = PLAYER_EFFECT_ID_END - TASK_PLAYER_EFFECT_FIRST
};

/* a sample's alpha is the skater's lean, made positive, times
 * TRACK_ALPHA_PER_LEAN plus TRACK_ALPHA_BASE, up to TRACK_ALPHA_MAX */
#define TRACK_ALPHA_PER_LEAN 48
#define TRACK_ALPHA_BASE 16
#define TRACK_ALPHA_MAX 255

/* set first_id and last_id to TASK_PLAYER_EFFECT_FIRST and
 * TASK_PLAYER_EFFECT_LAST, and bytes to sizeof(FadingTrack): the arguments
 * that create a FadingTrack */
#define FADING_TRACK_ARGS()                                                    \
    do {                                                                       \
        id_end = PLAYER_EFFECT_ID_END;                                         \
        last_id = id_end - 1;                                                  \
        first_id = id_end - PLAYER_EFFECT_ID_COUNT;                            \
        payload = sizeof(FadingTrack) - sizeof(Task);                          \
        bytes = sizeof(Task) + payload;                                        \
    } while (0)

void update_skate_tracks(Task *task)
{
    unsigned frame;
    unsigned points_end, point_offset;
    unsigned corners_end, corner_offset;
    unsigned delta_end, dx, dy, dz;
    SkateTracks *skates = (SkateTracks *)task;
    Player *player = (Player *)task->parent;
    unsigned i, j;
    unsigned count;
    int id;

    /* the original reads the parent unchecked */
#ifdef NONMATCHING
    if (!player) {
        delete_task(task);
        return;
    }
#endif
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        return;
    }

    points_end = MEMBER_OFFSET(Player, probes);
    point_offset = points_end - sizeof(player->points);
    corners_end = MEMBER_OFFSET(SkateTracks, count);
    corner_offset = corners_end - sizeof(skates->corners);

    for (i = 0; i < 2; ++i) {
        for (j = 0; j < 4; ++j) {
            int index = skate_track_corners[i][j];
            CORNER(corner_offset, j) =
                *vec_at((char *)player + point_offset, index);
        }
    }

    /* the original reads skate_track_frames[i].active[frame] whatever frame
     * is. the port's arm requires frame to index active */
    if ((player->motion == ACTION_SKATE || player->motion == ACTION_SPRINT) &&
#ifdef NONMATCHING
        player->motion_frame >= 0 && player->motion_frame < SKATE_FRAME_COUNT &&
#endif
        player->speed > SPEED_KMH(10)) {
        unsigned corners_start, count_offset;
        unsigned second_corner_offset, third_corner_offset;
        unsigned stick_lengths_offset, lean_offset;
        unsigned alpha_offset, second_alpha;
        unsigned id_end, last_id, first_id;
        unsigned payload, bytes;

        frame = (unsigned)player->motion_frame;

        delta_end = MEMBER_OFFSET(Player, collision_offset);
        dx = delta_end - (sizeof(Vec3) - MEMBER_OFFSET(Vec3, x));
        dy = delta_end - (sizeof(Vec3) - MEMBER_OFFSET(Vec3, y));
        dz = delta_end - (sizeof(Vec3) - MEMBER_OFFSET(Vec3, z));

        corners_start = MEMBER_OFFSET(SkateTracks, corners);
        count_offset = corners_start + sizeof(skates->corners);
        second_corner_offset = corners_start + sizeof(Vec3);
        third_corner_offset = corners_start + 2 * sizeof(Vec3);
        stick_lengths_offset = MEMBER_OFFSET(Player, stick_lengths);
        lean_offset = stick_lengths_offset + sizeof(player->stick_lengths);
        alpha_offset = corners_start - sizeof(skates->alpha);
        second_alpha =
            corners_start - (sizeof(skates->alpha) - sizeof(unsigned));

        FADING_TRACK_ARGS();

        for (i = 0; i < 2; ++i) {
            if (skate_track_frames[i].active[frame] &&
                (count = COUNT_AT(i)) < TRACK_MAX_SAMPLES) {
                int samples;
                char *second;
                float lean, opacity;
                unsigned alpha;

                /* each vertex moves up an index and by position_delta.
                 * vertices 0 and count * 2 + 1 then take the new sample */
                j = count * 2;
                if (j) {
                    unsigned cursor = (((int)j << 1) + j) * (int)sizeof(float);
                    do {
                        ADVANCE_AXIS(x);
                        ADVANCE_AXIS(y);
                        ADVANCE_AXIS(z);
                        skates->alpha[i][j] = skates->alpha[i][j - 1];
                        --j;
                        cursor -= sizeof(Vec3);
                    } while (j);
                }
                skates->positions[i][0] = CORNER(second_corner_offset, 0);
                samples = COUNT_AT(i);
                /* positions[i][samples * 2 + 1]. MOTION_KEY steps 3 * size
                 * bytes, so a size of 8 steps two vertices */
                *MOTION_KEY(Vec3,
                            (second = POSITION_BASE(positions[0][1])) +
                                i * (int)sizeof(skates->positions[0]),
                            samples, (int)(2 * sizeof(float))) =
                    CORNER(third_corner_offset, 0);
                lean = *(float *)((char *)player + lean_offset);
                if (lean < 0) {
                    lean = -lean;
                }
#ifdef NONMATCHING
                opacity = lean * TRACK_ALPHA_PER_LEAN + TRACK_ALPHA_BASE;
                alpha = opacity < TRACK_ALPHA_MAX ? (unsigned)opacity
                                                  : TRACK_ALPHA_MAX;
#else
                alpha = (unsigned)(opacity = lean * TRACK_ALPHA_PER_LEAN +
                                             TRACK_ALPHA_BASE);
                if ((unsigned)opacity > TRACK_ALPHA_MAX) {
                    alpha = TRACK_ALPHA_MAX;
                }
#endif
                /* the first sample is clear, so a track fades out at its
                 * oldest end */
                if (COUNT_AT(i)) {
                    LAST_ALPHA = alpha;
                    FIRST_ALPHA = alpha;
                } else {
                    FIRST_ALPHA = LAST_ALPHA = 0;
                }
                ++COUNT_AT(i);
            } else {
                /* init_fading_track copies the track before count clears */
                if (COUNT_AT(i) > 1) {
                    id = find_free_task_id(first_id, last_id);
                    if (id >= 0) {
                        create_task_with_arg(task, update_fading_track,
                                             (TaskCallback)draw_fading_track,
                                             init_fading_track, 0, bytes, id,
                                             (void *)(unsigned long)i, 0);
                    }
                }
                COUNT_AT(i) = 0;
            }
        }
    } else {
        unsigned byte_index;
        unsigned corners_start, count_offset;
        unsigned id_end, last_id, first_id;
        unsigned payload, bytes;
        SkateTracks *owner;

        i = 0;
        corners_start = MEMBER_OFFSET(SkateTracks, corners);
        count_offset = corners_start + sizeof(skates->corners);

        FADING_TRACK_ARGS();
        byte_index = 0;

        for (; i < 2; ++i, byte_index += sizeof(unsigned)) {
            if (*(unsigned *)((char *)(owner = skates) + count_offset +
                              byte_index) > 1) {
                id = find_free_task_id(first_id, last_id);
                if (id >= 0) {
                    create_task_with_arg(task, update_fading_track,
                                         (TaskCallback)draw_fading_track,
                                         init_fading_track, 0, bytes, id,
                                         (void *)(unsigned long)i, 0);
                }
            }
            *(unsigned *)((char *)(owner = skates) + count_offset +
                          byte_index) = 0;
        }
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}
