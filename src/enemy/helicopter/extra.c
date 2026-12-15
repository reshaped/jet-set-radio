#include "timing.h"
#include "enemy/enemy_tracking.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "enemy/helicopter/helicopter.h"

#pragma opt_common_subs off

void helicopter_wait_to_fire(Helicopter *v)
{
    if (!can_start_helicopter_detail(v)) {
        v->enemy->flags &= ~HELICOPTER_DETAIL_ACTIVE;
        v->detail = 0;
    } else if (--v->interval <= 0) {
        v->detail = enemy_shared_motion_d;
        v->detail_frame = 0;
        v->detail_action = HELICOPTER_DETAIL_FIRE;
        v->count = v->timing->repeat_count;
        v->enemy->flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
    }
}

void aim_helicopter_detail(Helicopter *v)
{
    Vec3 direction;

    motion_points(v->model, v->baked, 0, &helicopter_joint1_targets);
    direction = v->origin = helicopter_joint1_targets->dst[0];
    njSubVector(&direction, &helicopter_joint1_targets->dst[1]);
    aim_toward_vector(&v->aim, &direction, ANGLE_HALF_TURN);
    /* enemy_player_history is a ring of GAME_TICKS_PER_SECOND samples */
    if (v->history_delay >= GAME_TICKS_PER_SECOND) {
        v->history_index = enemy_history_index + 1;
        if (v->history_index >= GAME_TICKS_PER_SECOND) {
            v->history_index = 0;
        }
    } else {
        v->history_index = enemy_history_index - v->history_delay;
        if (v->history_index < 0) {
            v->history_index += GAME_TICKS_PER_SECOND;
        }
    }
}
