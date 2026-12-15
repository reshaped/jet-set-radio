#include "runtime.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "motion/vec3.h"

float horizontal_distance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x;
    float z = a->z - b->z;
    return game_sqrt(x * x + z * z);
}

/* with copy propagation off, here and again at angle_delta, CodeWarrior
 * reads mask where the code names it. it doesn't substitute ANGLE_MASK */
#pragma opt_propagation off
int approach_angle(int angle, int target, int step)
{
    int mask = ANGLE_MASK;
    angle &= mask;
    target = (unsigned short)target;
    if (angle < target) {
        if (target - angle < ANGLE_HALF_TURN) {
            if (target - angle < step) {
                return target;
            }
            return angle + step;
        } else {
            if (angle + ANGLE_FULL_TURN - target < step) {
                return target;
            }
            return angle - step;
        }
    } else {
        if (angle - target < ANGLE_HALF_TURN) {
            if (angle - target < step) {
                return target;
            }
            return angle - step;
        } else {
            if (target + ANGLE_FULL_TURN - angle < step) {
                return target;
            }
            return angle + step;
        }
    }
}

#pragma opt_propagation reset

float approach_value(float value, float target, float step)
{
    float diff = target - value;
    if (fabsf(diff) < step) {
        return target;
    }
    if (diff >= 0) {
        value += step;
    } else {
        value -= step;
    }
    return value;
}

int signed_angle(int angle)
{
    if (angle & ANGLE_HALF_TURN) {
        angle |= ANGLE_SIGN_EXTEND;
    } else {
        angle &= ANGLE_MASK;
    }
    return angle;
}

#pragma opt_propagation off
int angle_delta(int angle, int target)
{
    int diff;
    int mask = ANGLE_MASK;
    angle &= mask;
    target = (unsigned short)target;
    diff = target - angle;
    if (diff > ANGLE_MAX_SIGNED) {
        diff -= ANGLE_FULL_TURN;
    }
    if (diff < -ANGLE_HALF_TURN) {
        diff += ANGLE_FULL_TURN;
    }
    return diff;
}
