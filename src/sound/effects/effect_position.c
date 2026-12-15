#include "motion/math.h"
#include "motion/angles.h"
#include "sound/playback.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif

static inline float difference(const float *to, const float *from)
{
    float a = *to;
    float b = *from;
    return a - b;
}

void position_effect(SoundEffect *effect, Vec3 *position)
{
    float z, xx, yy, zz;
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    if (!effect) {
        return;
    }

    effect->previous = effect->current;
    if (position) {
        effect->current.position.x = position->x;
        effect->current.position.y = position->y;
        effect->current.position.z = position->z;
    }

    effect->current.velocity.x =
        difference(&effect->current.position.x, &effect->previous.position.x);
    effect->current.velocity.y =
        difference(&effect->current.position.y, &effect->previous.position.y);
    effect->current.velocity.z =
        difference(&effect->current.position.z, &effect->previous.position.z);
    z = effect->current.velocity.z;
    xx = effect->current.velocity.x * effect->current.velocity.x;
    yy = effect->current.velocity.y * effect->current.velocity.y;
    zz = z * z;
    effect->current.speed = njSqrt(xx + yy + zz);

    effect->current.delta.x =
        difference(&effect->current.position.x, &effects->listener.position.x);
    effect->current.delta.y =
        difference(&effect->current.position.y, &effects->listener.position.y);
    effect->current.delta.z =
        difference(&effect->current.position.z, &effects->listener.position.z);
    z = effect->current.delta.z;
    xx = effect->current.delta.x * effect->current.delta.x;
    yy = effect->current.delta.y * effect->current.delta.y;
    zz = z * z;
    effect->current.distance = njSqrt(xx + yy + zz);
    effect->current.horizontal =
        njSqrt(effect->current.delta.x * effect->current.delta.x +
               effect->current.delta.z * effect->current.delta.z);

    if ((effect->current.angle = game_angle(effect->current.delta.x,
                                            effect->current.delta.z)) < 0) {
        effect->current.angle += ANGLE_FULL_TURN;
    }
    effect->current.separation =
        effect->current.angle - effects->listener.angle;
    if (effect->current.separation > 0) {
        effect->current.pan_sign = -1;
    } else if (effect->current.separation < 0) {
        effect->current.pan_sign = 1;
        effect->current.separation = -effect->current.separation;
    } else {
        effect->current.pan_sign = 0;
    }
}
