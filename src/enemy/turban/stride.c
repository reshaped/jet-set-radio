#pragma opt_common_subs off
#include "timing.h"
#include "runtime.h"
#include "enemy/turban/turban.h"

/* the speed that gives TURBAN_CLIP_FAST_STRIDE the whole run.
 * turban_settings sets move_speed to KMH(30), which this matches to within
 * rounding */
#define FAST_STRIDE_SPEED (2.777778F * MOTION_STEP)

/* the most stride_weight moves in a tick */
#define STRIDE_WEIGHT_STEP 0.1F

void blend_turban_stride(Turban *enemy)
{
    float amount = enemy->owner->speed;
    float delta;
    enemy->motion = turban_motions[TURBAN_CLIP_STRIDE];
    enemy->blend = turban_motions[TURBAN_CLIP_FAST_STRIDE];
    enemy->blend_frame = enemy->frame = enemy->stride_frame;
    amount /= FAST_STRIDE_SPEED;
    if (amount > 1.0F) {
        amount = 1.0F;
    }
    delta = amount - enemy->stride_weight;
    if (fabsf(delta) < STRIDE_WEIGHT_STEP) {
        enemy->stride_weight = amount;
    } else if (delta > 0.0F) {
        enemy->stride_weight += STRIDE_WEIGHT_STEP;
    } else {
        enemy->stride_weight -= STRIDE_WEIGHT_STEP;
    }
    enemy->weight = enemy->stride_weight;
    advance_motion(turban_motions[TURBAN_CLIP_STRIDE], &enemy->stride_frame,
                   1.0F, MOTION_LOOP);
}
