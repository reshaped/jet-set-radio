/* defines the camera evaluator under the name in EVALUATE_CAMERA, which the
 * includer sets. camera.h states its contract as evaluate_camera */
#include "motion/vector.h"
#include "motion/camera.h"
#ifdef NONMATCHING
#include "motion/angles.h"
#include "motion/math.h"
#endif

void EVALUATE_CAMERA(Camera *out, Camera *base_camera, KeyMotion *motion,
                     float frame)
{
    CameraKeys *keys;
    VectorKey *positions;
    VectorKey *targets;
    CameraAngleKey *rolls;
    CameraAngleKey *angles;
    float position_count, target_count, roll_count, angle_count;
    float t, remaining;
    int index;

#ifdef NONMATCHING
    /* the port returns base_camera for a frame that isn't finite, is negative,
     * or is too large for index */
    if (!finite_float(frame) || frame < 0.0F || frame >= 2147483648.0F) {
        *out = *base_camera;
        return;
    }
#endif
    index = floorf(frame);
    t = frame - index;
    remaining = 1 - t;
    keys = motion->tracks;
    positions = keys->positions;
    targets = keys->targets;
    rolls = keys->rolls;
    angles = keys->angles;
    position_count = keys->position_count;
    target_count = keys->target_count;
    roll_count = keys->roll_count;
    angle_count = keys->angle_count;

    *out = *base_camera;
#ifdef NONMATCHING
    if (index < 0) {
        return;
    }
#endif
    /* the port leaves a channel that lacks the key after index. the original
     * reads that key unchecked */
    if ((motion->channels & CAM_CHANNEL_POSITION) && frame < position_count
#ifdef NONMATCHING
        && positions && (unsigned)(index + 1) < keys->position_count
#endif
    ) {
        out->position.x = positions[index].value.x * remaining +
                          positions[index + 1].value.x * t;
        out->position.y = positions[index].value.y * remaining +
                          positions[index + 1].value.y * t;
        out->position.z = positions[index].value.z * remaining +
                          positions[index + 1].value.z * t;
    }
    if ((motion->channels & CAM_CHANNEL_TARGET) && frame < target_count &&
        frame < position_count
#ifdef NONMATCHING
        && positions && targets &&
        (unsigned)(index + 1) < keys->position_count &&
        (unsigned)(index + 1) < keys->target_count
#endif
    ) {
        Vec3 direction;
        float px, py, pz, tx, ty, tz;

        px = positions[index].value.x * remaining +
             positions[index + 1].value.x * t;
        py = positions[index].value.y * remaining +
             positions[index + 1].value.y * t;
        pz = positions[index].value.z * remaining +
             positions[index + 1].value.z * t;
        tx =
            targets[index].value.x * remaining + targets[index + 1].value.x * t;
        ty =
            targets[index].value.y * remaining + targets[index + 1].value.y * t;
        tz =
            targets[index].value.z * remaining + targets[index + 1].value.z * t;
        direction.x = tx - px;
        direction.y = ty - py;
        direction.z = tz - pz;
        njUnitVector(&direction);
        out->direction.x = direction.x;
        out->direction.y = direction.y;
        out->direction.z = direction.z;
    }
    if ((motion->channels & CAM_CHANNEL_ROLL) && frame < roll_count
#ifdef NONMATCHING
        && rolls && (unsigned)(index + 1) < keys->roll_count
#endif
    ) {
#ifdef NONMATCHING
        /* the port rolls the shorter way round. the original blends the two
         * values as they are */
        int delta = rolls[index + 1].value - rolls[index].value;
        if (delta > ANGLE_HALF_TURN) {
            delta -= ANGLE_FULL_TURN;
        } else if (delta < -ANGLE_HALF_TURN) {
            delta += ANGLE_FULL_TURN;
        }
        out->roll = delta * t + rolls[index].value;
#else
        out->roll = rolls[index].value * remaining + rolls[index + 1].value * t;
#endif
    }
    if ((motion->channels & CAM_CHANNEL_ANGLE) && frame < angle_count
#ifdef NONMATCHING
        && angles && (unsigned)(index + 1) < keys->angle_count
#endif
    ) {
        out->angle =
            angles[index].value * remaining + angles[index + 1].value * t;
    }
}
