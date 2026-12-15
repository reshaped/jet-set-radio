#include "system/member_offset.h"
#include "effect/ribbon.h"

#ifdef __MWERKS__
#pragma opt_unroll_loops off
#endif

/* the skater's point for one end of one of its two ribbons. which picks the
 * ribbon and end picks its end, each 0 or 1 */
#define ENDPOINT(player, which, end)                                           \
    *vec_at((player)->points, ribbon_endpoints[(which) * 2 + (end)])
/* the alpha of the oldest pair drawn. the newest pair's is 0 */
#define RIBBON_ALPHA_MAX 255U

/* the shift reaches its fields by byte offsets. DELTA_OFFSET(axis) is the
 * offset of Player.position_delta.axis. PRIOR_OFFSET(end, axis) is the offset
 * of endpoint end's axis in the pair before RibbonTask.history[0][0]. from
 * there, row i's pair j is history[i][j - 1] */
#define PAIR_SIZE sizeof(ribbon->history[0][0])
#define DELTA_OFFSET(axis)                                                     \
    (delta_end - (sizeof(Vec3) - MEMBER_OFFSET(Vec3, axis)))
#define PRIOR_OFFSET(end, axis)                                                \
    (history_offset -                                                          \
     (PAIR_SIZE - ((end) * sizeof(Vec3) + MEMBER_OFFSET(Vec3, axis))))

/* FIRST_ENDPOINT_ROWS(axis) points dest_axis at axis of ribbon i's first
 * endpoint in history[i][0]. it points prev_axis at the same axis in the pair
 * before it. SAMPLE(row) is the float j pairs past row. ADVANCE_FIRST(axis)
 * sets pair j's first endpoint's axis to pair j - 1's plus position_delta's.
 * PREVIOUS_SECOND(axis) is pair j - 1's second endpoint's axis */
#define FIRST_ENDPOINT_ROWS(axis)                                              \
    do {                                                                       \
        dest_##axis = (char *)ribbon;                                          \
        dest_##axis += MEMBER_OFFSET(RibbonTask, history[0][0][0].axis);       \
        dest_##axis += i * (int)sizeof(ribbon->history[0]);                    \
        prev_##axis = (char *)ribbon;                                          \
        prev_##axis += p0##axis;                                               \
        prev_##axis += i * (int)sizeof(ribbon->history[0]);                    \
    } while (0)
#define SAMPLE(row) (*(float *)((row) + j * (int)PAIR_SIZE))
#define ADVANCE_FIRST(axis)                                                    \
    do {                                                                       \
        move_##axis = (char *)player;                                          \
        move_##axis += d##axis;                                                \
        SAMPLE(dest_##axis) = SAMPLE(prev_##axis) + *(float *)move_##axis;     \
    } while (0)
#define PREVIOUS_SECOND(axis)                                                  \
    (*(float *)((char *)ribbon + (offset = p1##axis) +                         \
                i * (int)sizeof(ribbon->history[0]) + j * (int)PAIR_SIZE))

#define INTERPOLATE(first, second, field)                                      \
    (ribbon_uv[first].field +                                                  \
     (ribbon_uv[second].field - ribbon_uv[first].field) * j /                  \
         (ribbon->count - 1))

void update_ribbon(Task *task)
{
    RibbonTask *ribbon = RIBBON(task);
    int delta_x, delta_y, delta_z;
    int first_x, first_y, first_z, second_x, second_y, second_z;
    unsigned i, j, last;
    unsigned delta_end, history_offset;
    Player *owner;
    Vec3(*points)[RIBBON_POINTS];
    Player *player = (Player *)task->parent;

    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        return;
    }

    delta_end = MEMBER_OFFSET(Player, position_delta) + sizeof(Vec3);
    history_offset = MEMBER_OFFSET(RibbonTask, history);
    delta_x = DELTA_OFFSET(x);
    first_x = PRIOR_OFFSET(0, x);
    delta_y = DELTA_OFFSET(y);
    first_y = PRIOR_OFFSET(0, y);
    delta_z = DELTA_OFFSET(z);
    first_z = PRIOR_OFFSET(0, z);
    second_x = PRIOR_OFFSET(1, x);
    second_y = PRIOR_OFFSET(1, y);
    second_z = PRIOR_OFFSET(1, z);

    /* the shift runs from the oldest pair down, so each pair is read before
     * it is replaced */
    for (i = 0; i < 2; i++) {
        unsigned p0x = first_x, p0y = first_y, p0z = first_z;
        unsigned p1x = second_x, p1y = second_y, p1z = second_z;
        unsigned dx = delta_x, dy = delta_y, dz = delta_z;

        for (j = RIBBON_HISTORY - 1; j > 0; j--) {
            char *dest_x, *prev_x, *dest_y, *prev_y, *dest_z, *prev_z;
            char *move_x, *move_y, *move_z;
            unsigned offset;

            FIRST_ENDPOINT_ROWS(x);
            FIRST_ENDPOINT_ROWS(y);
            FIRST_ENDPOINT_ROWS(z);
            ADVANCE_FIRST(x);
            ADVANCE_FIRST(y);
            ADVANCE_FIRST(z);
            ribbon->history[i][j][1].x = PREVIOUS_SECOND(x) + *(float *)move_x;
            ribbon->history[i][j][1].y = PREVIOUS_SECOND(y) + *(float *)move_y;
            ribbon->history[i][j][1].z = PREVIOUS_SECOND(z) + *(float *)move_z;
        }
    }
    for (i = 0; i < 2; i++) {
        ribbon->history[i][0][0] = ENDPOINT(player, i, 0);
        ribbon->history[i][0][1] = ENDPOINT((owner = player), i, 1);
    }

    if ((player->action_motion_flags & PLAYER_MOTION_RIBBON) &&
        player->right_trigger_held) {
        if (ribbon->count < RIBBON_VISIBLE) {
            ribbon->count++;
        }
    } else if (ribbon->count) {
        ribbon->count--;
    }

    /* a ribbon needs two pairs: the uv and alpha below divide by count - 1 */
    if (ribbon->count >= 2) {
        ribbon->visible = 1;
        last = ribbon->count * 2 - 1;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < ribbon->count; j++) {
                ribbon->points[i][j] = ribbon->history[i][j][0];
                *vec_at((points = ribbon->points)[i], last - j) =
                    ribbon->history[i][j][1];
            }
        }
        for (i = 0; i < 2; i++) {
            for (j = 0; j < ribbon->count; j++) {
                ribbon->uv[i][j].u = INTERPOLATE(0, 1, u);
                ribbon->uv[i][j].v = INTERPOLATE(0, 1, v);
                ribbon->uv[i][last - j].u = INTERPOLATE(2, 3, u);
                ribbon->uv[i][last - j].v = INTERPOLATE(2, 3, v);
            }
        }
        for (i = 0; i < 2; i++) {
            for (j = 0; j < ribbon->count; j++) {
                ribbon->colors[i][j] =
                    (RIBBON_ALPHA_MAX * j / (ribbon->count - 1) << 24) |
                    0xffffff;
                ribbon->colors[i][last - j] =
                    (RIBBON_ALPHA_MAX * j / (ribbon->count - 1) << 24) |
                    0xffffff;
            }
        }
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
    } else {
        ribbon->visible = 0;
    }
}
