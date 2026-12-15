#include "timing.h"
#include "enemy/enemy_movement.h"
#include "enemy/enemy_tracking.h"
#include "motion/aim.h"
#include "ninja_memory.h"
#include "enemy/beam/beam.h"

void beam_start(Task *task)
{
    if (!BEAM(task)->variant) {
        BEAM(task)->body = create_body(4, 5, 0, &enemy_beam_body);
    } else {
        BEAM(task)->group = create_collision_group(&enemy_panel_model);
    }
    angles_to_vector(&BEAM(task)->owner->rotation, &BEAM(task)->direction);
    BEAM(task)->owner->flags |= (SNIPER_CULLED | ENEMY_HIDDEN);
    BEAM(task)->state = SNIPER_WAIT;
    njMemCopy(&BEAM(task)->rotation, &BEAM(task)->owner->rotation,
              sizeof(Angles));
    BEAM(task)->previous_yaw = BEAM(task)->owner->rotation.y;
}

void beam_wait_for_activation(Task *task)
{
    if (BEAM(task)->owner->flags & SNIPER_CULLED) {
        BEAM(task)->owner->flags &= ~ENEMY_HIDDEN;
        BEAM(task)->state = SNIPER_CHECK_PATH;
        BEAM(task)->owner->timer = 0;
    } else if (BEAM(task)->owner->flags & ENEMY_STOP_REQUEST) {
        BEAM(task)->owner->flags |= ENEMY_DEPARTED;
        delete_task(task);
    }
}

void beam_check_path(Task *task)
{
    if ((BEAM(task)->owner->flags & ENEMY_STOP_REQUEST) ||
        beam_player_ahead_in_range(task)) {
        BEAM(task)->state = SNIPER_AIM_RETREAT;
        BEAM(task)->animation = SNIPER_ANIM_BEGIN_RETREAT;
        return;
    }
    BEAM(task)->previous_yaw = BEAM(task)->owner->rotation.y;
    if ((int)BEAM(task)->owner->timer-- <= 0) {
        BEAM(task)->owner->timer = enemy_beam_settings.delay;
        if (poll_enemy_trigger(BEAM(task)->owner)) {
            BEAM(task)->state = SNIPER_TRACK;
            BEAM(task)->history_index = enemy_history_index;
            if (BEAM(task)->history_index < 0) {
                BEAM(task)->history_index += PLAYER_HISTORY;
            }
        }
    }
}
