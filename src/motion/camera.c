#include "motion/vector.h"
#include "motion/angles.h"
#include "ninja_memory.h"
#include "motion/camera.h"

void sample_camera(Camera *camera, KeyMotion *motion, Camera *out, float frame)
{
    CameraKeys *keys = motion->tracks;
    unsigned index;

    njMemCopy(out, camera, sizeof(Camera));
    if (keys->positions
#ifdef NONMATCHING
        && keys->position_count
#endif
    ) {
        VectorKey *key = keys->positions;
        unsigned first;
        index = keys->position_count - 1;
        first = key->frame;
        for (;;) {
            if (!(frame < key[index].frame - first)
#ifdef NONMATCHING
                || index == 0
#endif
            ) {
                break;
            }
            --index;
        }
        key += index;
        if (index == keys->position_count - 1) {
            njCalcPoint(0, &key->value, &out->position);
        } else {
            Vec3 value;
            float t = frame - (key->frame - first);
            VectorKey *next = key;
            interpolate_vector(&value, &key->value, &(++next)->value, t);
            njCalcPoint(0, &value, &out->position);
        }
    }
    if (keys->targets
#ifdef NONMATCHING
        && keys->target_count
#endif
    ) {
        VectorKey *key = keys->targets;
        unsigned first;
        index = keys->target_count - 1;
        first = key->frame;
        for (;;) {
            if (!(frame < key[index].frame - first)
#ifdef NONMATCHING
                || index == 0
#endif
            ) {
                break;
            }
            --index;
        }
        key += index;
        if (index == keys->target_count - 1) {
            njCalcPoint(0, &key->value, &out->direction);
        } else {
            Vec3 value;
            float t = frame - (key->frame - first);
            VectorKey *next = key;
            interpolate_vector(&value, &key->value, &(++next)->value, t);
            njCalcPoint(0, &value, &out->direction);
        }
        out->direction.x -= out->position.x;
        out->direction.y -= out->position.y;
        out->direction.z -= out->position.z;
        njUnitVector(&out->direction);
    }
    if (keys->rolls
#ifdef NONMATCHING
        && keys->roll_count
#endif
    ) {
        CameraAngleKey *key = keys->rolls;
        unsigned first;
        index = keys->roll_count - 1;
        first = key->frame;
        for (;;) {
            if (!(frame < key[index].frame - first)
#ifdef NONMATCHING
                || index == 0
#endif
            ) {
                break;
            }
            --index;
        }
        key += index;
        if (index == keys->roll_count - 1) {
            out->roll = key->value;
        } else {
            float t = frame - (key->frame - first);
            CameraAngleKey *next = key + 1;
            int delta = next->value - key->value;
            if (delta > ANGLE_HALF_TURN) {
                delta -= ANGLE_FULL_TURN;
            } else if (delta < -ANGLE_HALF_TURN) {
                delta += ANGLE_FULL_TURN;
            }
            out->roll = delta * t + key->value;
        }
    }
    if (keys->angles
#ifdef NONMATCHING
        && keys->angle_count
#endif
    ) {
        CameraAngleKey *key = keys->angles;
        unsigned first;
        index = keys->angle_count - 1;
        first = key->frame;
        for (;;) {
            if (!(frame < key[index].frame - first)
#ifdef NONMATCHING
                || index == 0
#endif
            ) {
                break;
            }
            --index;
        }
        key += index;
        if (index == keys->angle_count - 1) {
            out->angle = key->value;
        } else {
            float t = frame - (key->frame - first);
            CameraAngleKey *next = key + 1;
            int delta = next->value - key->value;
            if (delta > ANGLE_HALF_TURN) {
                delta -= ANGLE_FULL_TURN;
            } else if (delta < -ANGLE_HALF_TURN) {
                delta += ANGLE_FULL_TURN;
            }
            out->angle = delta * t + key->value;
        }
    }
}
