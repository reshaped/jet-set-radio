/* the states of a beam effect after BEAM_AIM, in the order of BeamState. a
 * BEAM_PROBE effect only reports: it writes whether its line was blocked to
 * *result and ends */
#include "collision/contact.h"
#include "motion/angles.h"
#include "enemy/enemy_shared_effect.h"

void enemy_effect_probe_line(Task *task)
{
    if (EFFECT(task)->line_hit) {
        SegmentHit *hit;
        if (EFFECT(task)->mode == BEAM_PROBE) {
            EFFECT(task)->state = BEAM_FINISH;
            *EFFECT(task)->result = 1;
            return;
        }
        hit = EFFECT(task)->line_hit->data;
        EFFECT(task)->position = hit->point;
        EFFECT(task)->rotation.x = ANGLE_QUARTER_TURN;
        EFFECT(task)->rotation.y = EFFECT(task)->rotation.z = 0;
        aim_toward_vector(&EFFECT(task)->rotation, &hit->plane.normal,
                          ANGLE_HALF_TURN);
        EFFECT(task)->state = BEAM_ANIMATE;
        EFFECT(task)->flags = 0;
    } else if (EFFECT(task)->mode == BEAM_PROBE) {
        EFFECT(task)->state = BEAM_FINISH;
        *EFFECT(task)->result = 0;
    } else if (EFFECT(task)->mode == BEAM_GROUND) {
        EFFECT(task)->state = BEAM_CHECK_GROUND;
    } else {
        EFFECT(task)->position = EFFECT(task)->target;
        EFFECT(task)->state = BEAM_CHECK_BODY;
    }
}

void enemy_effect_check_body(Task *task)
{
    if (EFFECT(task)->body_hits) {
        EFFECT(task)->state = BEAM_FINISH;
    } else {
        probe_enemy_effect_ground(task);
        EFFECT(task)->state = BEAM_PLACE;
    }
}

void enemy_effect_check_ground(Task *task)
{
    EnemyEffect *e = EFFECT(task);
    probe_enemy_effect_ground(task);
    e->state = BEAM_PLACE;
}

void enemy_effect_place(Task *task)
{
    place_enemy_effect(task);
}

void enemy_effect_advance_motion(Task *task)
{
    if (advance_motion(EFFECT(task)->motion, &EFFECT(task)->frame, 1,
                       MOTION_CLAMP)) {
        EFFECT(task)->state = BEAM_FINISH;
    }
}

void enemy_effect_finish(Task *task)
{
    delete_task(task);
}
