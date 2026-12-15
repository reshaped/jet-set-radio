#include "enemy/squad/pack.h"
#include "motion/angles.h"
#include "motion/add.h"

/* PackMember.angle picks DOG_CLIP_TILT's frame. a quarter turn takes frame 0,
 * no turn TILT_MIDDLE_FRAME, and minus a quarter turn TILT_LAST_FRAME. the
 * angles between take frames in proportion. TILT_SECOND_HALF counts the frames
 * from the middle to the last */
#define TILT_MIDDLE_FRAME 9.0F
#define TILT_LAST_FRAME 19.0F
#define TILT_SECOND_HALF 10.0F
/* ANGLE_QUARTER_TURN, as a float */
#define FLOAT_QUARTER_TURN 16384.0F

#pragma opt_propagation off
void tilt_pack_member(Task *task)
{
    EnemyMember *v = MEMBER(task);
    Motion *motion = v->motions[DOG_CLIP_TILT];
    int angle = PACK(task)->angle;
    float frame, d;

    if (!motion || motion == UNUSED_MOTION) {
        return;
    }
    if (!angle) {
        return;
    }
    if (angle > 0) {
        if (angle >= ANGLE_QUARTER_TURN) {
            frame = 0.0F;
        } else {
            frame = TILT_MIDDLE_FRAME;
            d = (ANGLE_QUARTER_TURN - angle) / FLOAT_QUARTER_TURN;
            frame *= d;
        }
    } else {
        if (angle <= -ANGLE_QUARTER_TURN) {
            frame = TILT_LAST_FRAME;
        } else {
            frame = TILT_LAST_FRAME;
            frame -= (angle + ANGLE_QUARTER_TURN) * TILT_SECOND_HALF /
                     FLOAT_QUARTER_TURN;
        }
    }
    bake_additive(v->model, v->motion, 0, v->motion, 0.0F, motion, frame);
}
