#include "stages/collision.h"
#include "stages/models.h"
#include "stages/maps.h"
#include "stages/stage_time.h"
#include "stages/draw.h"
#include "collision/query.h"
#include "stages/benten/district.h"

/* the length of stage3_extra_collision and stage3_extra_groups */
#define EXTRA_COLLISION_COUNT 10L

void init_stage3_collision(Task *task)
{
    int i;

    njPushMatrixEx();
    for (i = 0; i < EXTRA_COLLISION_COUNT; ++i) {
        if (stage3_extra_collision[i] && !stage3_extra_groups[i]) {
            stage3_extra_groups[i] =
                create_collision_group(stage3_extra_collision[i]);
        }
    }
    njPopMatrixEx();
}

void free_stage3_collision(Task *task)
{
    int i;

    for (i = 0; i < EXTRA_COLLISION_COUNT; ++i) {
        if (stage3_extra_groups[i]) {
            free_collision_group(stage3_extra_groups[i]);
            stage3_extra_groups[i] = 0;
        }
    }
}

void register_stage3_collision(Task *task)
{
    int i;

    get_stage_cell();
    register_special(stage3_special_collision, TASK_STAGE);
    stage3_collision_hits = 0;
    for (i = 0; i < EXTRA_COLLISION_COUNT; ++i) {
        if (stage3_extra_groups[i]) {
            register_group(stage3_extra_groups[i], &stage3_collision_hits,
                           TASK_STAGE);
        }
    }
}
