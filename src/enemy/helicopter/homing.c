#include "timing.h"
#pragma opt_propagation off
#pragma opt_common_subs off
#include "runtime.h"
#include "draw/matrix.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/helicopter/effect.h"
#include "player/player.h"
#include "stages/draw.h"

/* the shot's top speed, which it reaches in half a second. at 30 ticks a
 * second this is KMH(60). under JGR_PAL50 it is the next float above
 * KMH(60) */
#define MAX_SPEED (5.555556F * MOTION_STEP)
/* 15 degrees, the most either axis turns a tick */
#define MAX_TURN 0xaaa
/* each axis's turn a tick grows by this, up to MAX_TURN */
#define TURN_GROWTH 16
/* each swing's phase_step is PHASE_STEP_MIN, plus up to PHASE_STEP_SPREAD
 * at random */
#define PHASE_STEP_MIN 1024
#define PHASE_STEP_SPREAD 256
/* the share of radius a swing keeps each tick */
#define RADIUS_DECAY 0.99F
#define ANGLE_DIFF(a, b)                                                       \
    (signed_angle_difference(a, b) < 0 ? -signed_angle_difference(a, b)        \
                                       : signed_angle_difference(a, b))
/* the clamp sets e->step to MAX_TURN, held in limit as the original holds
 * it in a register */
#define ADJUST_STEP(axis, step)                                                \
    do {                                                                       \
        int diff = ANGLE_DIFF(aim.axis, e->rotation.axis);                     \
        if (e->step > diff) {                                                  \
            e->step = diff;                                                    \
        } else {                                                               \
            int limit;                                                         \
            e->step = step_angle(e->step, diff, TURN_GROWTH);                  \
            if (e->step > (limit = MAX_TURN))                                  \
                e->step = limit;                                               \
        }                                                                      \
    } while (0)

void steer_helicopter_effect(HelicopterEffect *e)
{
    Player *player;
    Vec3 delta;
    Angles aim;
    HelicopterEffect *dest;
    float amplitude;

    if (e->speed < MAX_SPEED) {
        e->speed += MAX_SPEED / (GAME_TICKS_PER_SECOND * 0.5F);
        if (e->speed > MAX_SPEED) {
            e->speed = MAX_SPEED;
        }
    }
    player = (Player *)find_task(TASK_PLAYER);
    if (!player) {
        delete_task(&e->task);
        return;
    }
    delta = player->position;
    njSubVector(&delta, &e->position);
    if (delta.x == 0 && delta.y == 0 && delta.z == 0) {
        e->state = HELICOPTER_EFFECT_IMPACT;
        return;
    }
    aim_toward_vector(&aim, &delta, ANGLE_HALF_TURN);
    ADJUST_STEP(x, pitch_step);
    ADJUST_STEP(y, yaw_step);
    e->rotation.x = step_angle(e->rotation.x, aim.x, e->pitch_step);
    e->rotation.y = step_angle(e->rotation.y, aim.y, e->yaw_step);
    /* dest is always e. these spellings build the original's code */
    angles_to_vector(&(dest = e)->rotation, &e->direction);
    njUnitVector(&(dest = e)->direction);
    (dest = e)->center.x += e->direction.x * e->speed;
    (dest = e)->center.y += e->direction.y * e->speed;
    e->center.z += e->direction.z * e->speed;
    {
        /* the same add as e->phase += e->phase_step, through a pointer as
         * the original does it */
        int *phase = &e->phase;
        *phase = e->phase_step + *phase;
    }
    if (e->phase >= ANGLE_FULL_TURN) {
        Vec3 axis = helicopter_x_axis;
        float value = rand() / RAND_RANGE;
        int angle;

        e->phase = 0;
        angle = value * (int)ANGLE_HALF_TURN;
        e->phase_step = value * PHASE_STEP_SPREAD + PHASE_STEP_MIN;
        njPushMatrixEx();
        njUnitMatrix(0);
        rotate_z(angle);
        transform_vector(&axis, &e->axis);
        njPopMatrixEx();
    }
    amplitude = e->radius * njSin(e->phase);
    e->position.x = e->axis.x * amplitude + e->center.x;
    e->position.y = e->axis.y * amplitude + e->center.y;
    e->position.z = e->axis.z * amplitude + e->center.z;
    e->radius *= RADIUS_DECAY;
}
