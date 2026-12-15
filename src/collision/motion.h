#ifndef JGR_COLLISION_MOTION_H
#define JGR_COLLISION_MOTION_H

#include "collision/body_model.h"
#include "motion/vector.h"
#include "motion/sampling.h"
#include "draw/matrix.h"

#define UNSET_BOUND 3.4e-37F

#ifdef NONMATCHING
/* the port's check of frame against a motion of count frames. it returns 0
 * for no frames, or for a frame that is infinite, NaN or 2^32 or more. it
 * otherwise holds a negative frame at 0 and wraps one at count or past into
 * [0, count). it then returns 1 */
static inline int collision_frame(float *frame, unsigned count)
{
    if (!count || !finite_float(*frame) || *frame >= 0x1p32F) {
        return 0;
    }
    if (*frame < 0) {
        *frame = 0;
    } else if (*frame >= count) {
        unsigned whole = (unsigned)*frame;
        *frame = (whole % count) + (*frame - whole);
    }
    return 1;
}
#endif

#if defined(DREAMCAST) && defined(NONMATCHING)
ZAM_INLINE void zam_collision_njCalcPoint(float matrix[4][4], Vec3 *in,
                                          Vec3 *out)
{
    if (matrix == NULL) {
        shz_vec3_t r =
            shz_xmtrx_transform_point3(shz_vec3_init(in->x, in->y, in->z));
        *out = (Vec3){r.x, r.y, r.z};
    } else {
        (njCalcPoint)(matrix, in, out);
    }
}
#define njCalcPoint(m, in, out) zam_collision_njCalcPoint(m, in, out)
#endif

/* these pose node's part under the current matrix, grow bounds to enclose
 * it, and move node's attachments. a body's bounds whose radius is below 0
 * starts at the current matrix's origin. so does a group's whose min.x is
 * UNSET_BOUND */
void animate_body_part(CollisionModel *node, BodyPart *part,
                       BoundingSphere *bounds);
void animate_collision_part(CollisionModel *node, CollisionPart *part,
                            Bounds *bounds);

static inline void collision_position(CollisionModel *model, Vec3 *keys,
                                      MotionState *state)
{
    Vec3 value;
    if (state->track->channels & CHANNEL_POSITION) {
        interpolate_vector(&value, vec_at(keys, state->first),
                           vec_at(keys, state->second), state->weight);
        njTranslateEx(&value);
    } else {
        njTranslateEx(&model->position);
    }
}

static inline void collision_rotation(CollisionModel *model, Angles *keys,
                                      MotionState *state)
{
    Angles value;
    if (state->track->channels & CHANNEL_ROTATION) {
        interpolate_angles(&value, angles_at(keys, state->first),
                           angles_at(keys, state->second), state->weight);
        njRotateEx(&value, 0);
    } else {
        njRotateEx(&model->rotation, 0);
    }
}

static inline void collision_scale(CollisionModel *model, Vec3 *keys,
                                   MotionState *state)
{
    Vec3 value;
    float matrix[4][4];
    if (state->track->channels & CHANNEL_SCALE) {
        interpolate_vector(&value, vec_at(keys, state->first),
                           vec_at(keys, state->second), state->weight);
        njScaleEx(&value);
        /* animate_body_part scales a radius by matrix[3][3]. that element
         * thus holds the product of the animated Y scales from the root */
        njGetMatrix(MATRIX_ARG(matrix));
        matrix[3][3] *= value.y;
        njSetMatrix(0, MATRIX_ARG(matrix));
    } else {
        njScaleEx(&model->scale);
    }
}

static inline void collision_short_rotation(CollisionModel *model,
                                            ShortAngles *keys,
                                            MotionState *state)
{
    Angles value;
    if (state->track->channels & CHANNEL_SHORT_ANGLES) {
        interpolate_short_angles(&value, short_angles_at(keys, state->first),
                                 short_angles_at(keys, state->second),
                                 state->weight);
        njRotateEx(&value, 0);
    } else {
        njRotateEx(&model->rotation, 0);
    }
}

#endif
