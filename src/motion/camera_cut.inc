/* the cut test of a camera that plays a KeyMotion. the includer defines
 * CUT_SOURCE, the camera's type. its fields include motion and CUT_BASE, the
 * camera CUT_EVALUATE starts from. the includer also defines CUT_DISTANCE_SQ,
 * and the names CUT_CAN_INTERPOLATE, CUT_EVALUATE, CUT_TARGET and CUT_ANGLE */
#include "motion/camera.h"

#ifdef NONMATCHING
#include "motion/math.h"
#else
float fabsf(float value);
#ifdef COPY_CAMERA_EVALUATOR
void CUT_EVALUATE(Camera *, Camera *, KeyMotion *, float);
#endif
void CUT_TARGET(Vec3 *, Camera *, KeyMotion *, float);
void CUT_ANGLE(int *, Camera *, KeyMotion *, float);
#endif

/* the most the angle moves without a cut: 30 degrees, rounded down */
enum { CUT_ANGLE_LIMIT = 0x1555 };

static inline float camera_distance_sq(Vec3 *a, Vec3 *b)
{
    return (a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y) +
           (a->z - b->z) * (a->z - b->z);
}

/* 0 where the camera cuts between whole frames floor(frame) and
 * floor(frame) + 1, and 1 where it can interpolate between them. a cut moves
 * the position or the target a squared distance over CUT_DISTANCE_SQ, or the
 * angle by more than CUT_ANGLE_LIMIT */
int CUT_CAN_INTERPOLATE(CUT_SOURCE *camera, float frame)
{
    /* @bug the original evaluates frame i + 1, which reads key i + 2, past
     * the last key at a track's end. the port reads keys i and i + 1 itself */
#ifdef NONMATCHING
    KeyMotion *motion = camera->motion;
    CameraKeys *keys;
    unsigned i;
    if (!motion || !motion->tracks || !finite_float(frame) || frame < 0 ||
        frame + 1 >= motion->frames) {
        return 1;
    }
    i = (unsigned)frame;
    keys = motion->tracks;
    if ((motion->channels & CAM_CHANNEL_POSITION) && keys->positions &&
        i + 1 < keys->position_count &&
        camera_distance_sq(&keys->positions[i].value,
                           &keys->positions[i + 1].value) > CUT_DISTANCE_SQ) {
        return 0;
    }
    if ((motion->channels & CAM_CHANNEL_TARGET) && keys->targets &&
        i + 1 < keys->target_count &&
        camera_distance_sq(&keys->targets[i].value,
                           &keys->targets[i + 1].value) > CUT_DISTANCE_SQ) {
        return 0;
    }
    if ((motion->channels & CAM_CHANNEL_ANGLE) && keys->angles &&
        i + 1 < keys->angle_count) {
        int delta = keys->angles[i + 1].value - keys->angles[i].value;
        return delta >= -CUT_ANGLE_LIMIT && delta <= CUT_ANGLE_LIMIT;
    }
    return 1;
#else
    Camera a, b;
    Vec3 target_a, target_b;
    int angle_a, angle_b;

    CUT_EVALUATE(&a, camera->CUT_BASE, camera->motion, (int)frame);
    CUT_EVALUATE(&b, camera->CUT_BASE, camera->motion, (int)frame + 1);
    CUT_TARGET(&target_a, camera->CUT_BASE, camera->motion, (int)frame);
    CUT_TARGET(&target_b, camera->CUT_BASE, camera->motion, (int)frame + 1);
    CUT_ANGLE(&angle_a, camera->CUT_BASE, camera->motion, (int)frame);
    CUT_ANGLE(&angle_b, camera->CUT_BASE, camera->motion, (int)frame + 1);
    if (camera_distance_sq(&a.position, &b.position) > CUT_DISTANCE_SQ) {
        return 0;
    }
    if (camera_distance_sq(&target_a, &target_b) > CUT_DISTANCE_SQ) {
        return 0;
    }
    return (short)(int)fabsf((float)(angle_b - angle_a)) <= CUT_ANGLE_LIMIT;
#endif
}

#ifndef NONMATCHING

/* an includer that defines COPY_CAMERA_EVALUATOR compiles evaluate_camera
 * into itself again, as CUT_EVALUATE */
#ifdef COPY_CAMERA_EVALUATOR
#define EVALUATE_CAMERA CUT_EVALUATE
#include "motion/evaluate_camera.inc"
#undef EVALUATE_CAMERA
#endif

void CUT_TARGET(Vec3 *out, Camera *camera, KeyMotion *motion, float frame)
{
    float count;
    VectorKey *targets;
    CameraKeys *keys;
    float t, remaining;
    int index;

    index = floorf(frame);
    t = frame - index;
    remaining = 1 - t;
    keys = motion->tracks;
    targets = keys->targets;
    count = keys->target_count;
    if (motion->channels & CAM_CHANNEL_TARGET) {
        if (frame < count) {
            Vec3 target;
            target.x = targets[index].value.x * remaining +
                       targets[index + 1].value.x * t;
            target.y = targets[index].value.y * remaining +
                       targets[index + 1].value.y * t;
            target.z = targets[index].value.z * remaining +
                       targets[index + 1].value.z * t;
            *out = target;
        }
    } else {
        out->x = camera->position.x;
        out->y = camera->position.y;
        out->z = camera->position.z;
    }
}

void CUT_ANGLE(int *out, Camera *camera, KeyMotion *motion, float frame)
{
    float count;
    CameraAngleKey *angles;
    CameraKeys *keys;
    float t, remaining;
    int index;

    index = floorf(frame);
    t = frame - index;
    remaining = 1 - t;
    keys = motion->tracks;
    angles = keys->angles;
    count = keys->angle_count;
    if (motion->channels & CAM_CHANNEL_ANGLE) {
        if (frame < count) {
            *out =
                angles[index].value * remaining + angles[index + 1].value * t;
        }
    } else {
        *out = camera->angle;
    }
}
#endif
