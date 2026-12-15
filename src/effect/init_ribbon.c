#include "effect/ribbon.h"
#include "player/player_assets.h"

#pragma opt_common_subs off
#pragma opt_unroll_loops off

static inline Vec3 *ribbon_point(Vec3 *base, int index)
{
    return vec_at(base, index);
}

/* the skater's point for one end of one of its two ribbons. which picks the
 * ribbon and end picks its end, each 0 or 1 */
#define ENDPOINT(player, which, end)                                           \
    *ribbon_point((player)->points, ribbon_endpoints[(which) * 2 + (end)])

void init_ribbon(Task *task, void *arg)
{
    RibbonTask *ribbon = RIBBON(task);
    Player *player;
    unsigned i, j;
    if (task->parent && task->parent->id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, task->parent->id);
    }
    ribbon->textures = player_texture_4((int)arg);
    ribbon->count = 0;
    player = (Player *)task->parent;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < RIBBON_HISTORY; j++) {
            ribbon->history[i][j][0] = ENDPOINT(player, i, 0);
            ribbon->history[i][j][1] = ENDPOINT(player, i, 1);
        }
    }
}
