#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/beam/beam.h"

void aim_beam_task(Task *task)
{
    Vec3 delta;
    Angles rotation;
    if (BEAM(task)->owner->flags & SNIPER_LOCKED) {
        delta = *BEAM_SAMPLE(enemy_history_index);
    } else {
        delta = *BEAM_SAMPLE(BEAM(task)->history_index);
    }
    njSubVector(&delta, &BEAM(task)->owner->position);
    if (!BEAM(task)->variant) {
        BEAM(task)->previous_yaw = BEAM(task)->rotation.y;
        aim_toward_vector(&BEAM(task)->rotation, &delta, ANGLE_HALF_TURN);
    } else {
        /* @bug with the aimed entry less than 0.1 from the sniper on both x
         * and z, aim_toward_vector leaves rotation unset, and previous_yaw
         * takes whatever the stack held */
        aim_toward_vector(&rotation, &delta, ANGLE_HALF_TURN);
        BEAM(task)->previous_yaw = rotation.y;
    }
}
