/* the chunk motion steps and the interpolators they call. an interpolator
 * writes a factor's value at _nj_motion_data_info_.frame from its nb keys.
 * index is the last key at or before that frame. it runs from key index to the
 * next, which after the last is the first. t is the frames past key index over
 * the frames between the two. where the next key isn't later, the divisor is
 * one frame. after the last key, t can then pass 1 */
#include <machine.h>
#include "ninja/njcnkmotion.h"

#define HALF_TURN 0x8000
#define TURN 0x10000
/* 1 / 3 rounded to five places, for the Bezier interpolators' third of a
 * span */
#define THIRD 0.33333F

#ifndef NINJA_ZAM_H
void njQuaternionEx(NJS_QUATERNION *qua);
#endif

CnkNodeStep _nj_cnk_motion_data_func_;
CnkNodeStep _nj_cnk_motion_translate_;
CnkNodeStep _nj_cnk_motion_rotate_;
CnkNodeStep _nj_cnk_motion_rotate_qua_;
CnkNodeStep _nj_cnk_motion_scale_;
CnkNodeStep _nj_cnk_motion_rotate_zxy_;
CnkNodeStep _nj_cnk_motion_callback_;

void njCnkMotionData0(NJS_CNK_OBJECT *object);
void njCnkMotionData1(NJS_CNK_OBJECT *object);
void njCnkMotionData2(NJS_CNK_OBJECT *object);
void njCnkMotionData3(NJS_CNK_OBJECT *object);
void njCnkMotionData4(NJS_CNK_OBJECT *object);
CnkFloatInterp njCnkOverhauserMotionF;

CnkNodeStep _nj_cnk_motion_data_func_table_[5] = {
    njCnkMotionData0, njCnkMotionData1, njCnkMotionData2, njCnkMotionData3,
    njCnkMotionData4};

/* each table's interpolators for a linear motion, then for a spline. a spline
 * takes positions and scales through njCnkOverhauserMotionF, but angles stay
 * linear in both */
CnkFloatInterp *_nj_cnk_motion_int_f_func_table_[2] = {njCnkLinearMotionF,
                                                       njCnkOverhauserMotionF};
CnkAngleInterp *_nj_cnk_motion_int_a_func_table_[2] = {njCnkLinearMotionA,
                                                       njCnkLinearMotionA};
CnkAngleInterp *_nj_cnk_motion_int_a_func_table_old_[2] = {
    njCnkLinearMotionAOld, njCnkLinearMotionAOld};

/* a normalized lerp from key index to the next. the next key is negated where
 * its dot product with key index's is negative. the turn then takes the
 * shorter way. each key holds the real part first, as NJS_QUATERNION does */
void njCnkLinearMotionQ(NJS_MKEY_QUAT *keys, Uint32 index, Uint32 nb, Float *q)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_QUAT *key = &keys[index];
    NJS_MKEY_QUAT *next = &keys[(index + 1) % nb];
    Float t;
    Float s;
    Float dot;
    Float inv;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    dot = key->key[0] * next->key[0] + key->key[1] * next->key[1] +
          key->key[2] * next->key[2] + key->key[3] * next->key[3];
    if (dot < 0.0F) {
        t *= -1.0F;
    }
    q[0] = key->key[0] * s + next->key[0] * t;
    q[1] = key->key[1] * s + next->key[1] * t;
    q[2] = key->key[2] * s + next->key[2] * t;
    q[3] = key->key[3] * s + next->key[3] * t;
    inv = q[1] * q[1] + q[2] * q[2] + q[3] * q[3] + q[0] * q[0];
    inv = 1.0F / _builtin_sqrtf(inv);
    q[0] *= inv;
    q[1] *= inv;
    q[2] *= inv;
    q[3] *= inv;
}

void njCnkLinearMotionF(NJS_MKEY_F *keys, Uint32 index, Uint32 nb, Float *out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = &keys[(index + 1) % nb];
    Float t;
    Float s;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    out[0] = (key->key[0] * s) + (next->key[0] * t);
    out[1] = (key->key[1] * s) + (next->key[1] * t);
    out[2] = (key->key[2] * s) + (next->key[2] * t);
}

void njCnkLinearMotionA(NJS_MKEY_A *keys, Uint32 index, Uint32 nb, Angle *out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    Float t;
    Float s;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    out[0] = (Angle)(((Float)key->key[0] * s) + ((Float)next->key[0] * t));
    out[1] = (Angle)(((Float)key->key[1] * s) + ((Float)next->key[1] * t));
    out[2] = (Angle)(((Float)key->key[2] * s) + ((Float)next->key[2] * t));
}

void njCnkOverhauserMotionF(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                            Float *out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_F *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = &keys[(index + 1) % nb];
    NJS_MKEY_F *after = &keys[(index + 2) % nb];
    Float t;
    Float t2;
    Float t3;
    /* w0 to w3 weigh before, key, next and after, on a Catmull-Rom curve */
    Float w0;
    Float w1;
    Float w2;
    Float w3;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    t2 = t * t;
    t3 = t * t2;
    w0 = ((2.0F * t2) - t - t3) * 0.5F;
    w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
    w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
    w3 = (t3 - t2) * 0.5F;
    out[0] = (w0 * before->key[0]) + (w1 * key->key[0]) + (w2 * next->key[0]) +
             (w3 * after->key[0]);
    out[1] = (w0 * before->key[1]) + (w1 * key->key[1]) + (w2 * next->key[1]) +
             (w3 * after->key[1]);
    out[2] = (w0 * before->key[2]) + (w1 * key->key[2]) + (w2 * next->key[2]) +
             (w3 * after->key[2]);
}

void njCnkOverhauserMotionA(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                            Angle *out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_A *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    NJS_MKEY_A *after = &keys[(index + 2) % nb];
    Float t;
    Float t2;
    Float t3;
    /* w0 to w3 weigh before, key, next and after, on a Catmull-Rom curve */
    Float w0;
    Float w1;
    Float w2;
    Float w3;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    t2 = t * t;
    t3 = t * t2;
    w0 = ((2.0F * t2) - t - t3) * 0.5F;
    w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
    w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
    w3 = (t3 - t2) * 0.5F;
    out[0] = (Angle)((w0 * (Float)before->key[0]) + (w1 * (Float)key->key[0]) +
                     (w2 * (Float)next->key[0]) + (w3 * (Float)after->key[0]));
    out[1] = (Angle)((w0 * (Float)before->key[1]) + (w1 * (Float)key->key[1]) +
                     (w2 * (Float)next->key[1]) + (w3 * (Float)after->key[1]));
    out[2] = (Angle)((w0 * (Float)before->key[2]) + (w1 * (Float)key->key[2]) +
                     (w2 * (Float)next->key[2]) + (w3 * (Float)after->key[2]));
}

/* a cubic Bezier from key index to the next. its inner control points follow
 * the tangents at the two keys for a third of the span. a tangent averages the
 * slopes of the two spans at its key. each slope is weighed by the other
 * span's length in frames. the spans at index 0 and nb - 2 ignore the key past
 * their outer end. they extrapolate the tangent there from their own slope and
 * their inner neighbor's */
void njCnkBezierMotionF(NJS_MKEY_F *keys, Uint32 index, Uint32 nb, Float *out)
{
    NJS_MKEY_F *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = &keys[(index + 1) % nb];
    NJS_MKEY_F *after = &keys[(index + 2) % nb];
    Float following, preceding, span;
    Float t, t2, t3, s, s2, s3;
    Float left, right, third, w1, w2;
    Float d0, d1, d2, tangent1, tangent2, control1, control2;
    Uint32 i;

    span = (Float)next->keyframe - (Float)key->keyframe;
    if (span <= 0.0F) {
        span = 1.0F;
    }
    following = (Float)after->keyframe - (Float)next->keyframe;
    if (following <= 0.0F) {
        following = 1.0F;
    }
    preceding = (Float)key->keyframe - (Float)before->keyframe;
    if (preceding <= 0.0F) {
        preceding = 1.0F;
    }
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) / span;
    third = span * THIRD;
    right = span / (span + following);
    left = span / (span + preceding);
    s = 1.0F - t;
    t2 = t * t;
    s2 = s * s;
    t3 = t * t2;
    s3 = s * s2;
    w1 = t * s2 * 3.0F;
    w2 = t2 * s * 3.0F;
    if (index == nb - 2) {
        for (i = 0; i < 3; i++) {
            d1 = (Float)(next->key[i] - key->key[i]);
            d0 = (Float)(key->key[i] - before->key[i]);
            tangent1 = (1.0F - left) * d1 / span + left * d0 / preceding;
            tangent2 = (1.0F + left) * d1 / span - left * d0 / preceding;
            control1 = (Float)key->key[i] + tangent1 * third;
            control2 = (Float)next->key[i] - third * tangent2;
            out[i] = (s3 * (Float)key->key[i] + w1 * control1 + control2 * w2 +
                      t3 * (Float)next->key[i]);
        }
    } else if (index == 0) {
        for (i = 0; i < 3; i++) {
            d1 = (Float)(next->key[i] - key->key[i]);
            d2 = (Float)(after->key[i] - next->key[i]);
            tangent1 = (1.0F + right) * d1 / span - right * d2 / following;
            tangent2 = (1.0F - right) * d1 / span + right * d2 / following;
            control1 = (Float)key->key[i] + tangent1 * third;
            control2 = (Float)next->key[i] - third * tangent2;
            out[i] = (s3 * (Float)key->key[i] + w1 * control1 + control2 * w2 +
                      t3 * (Float)next->key[i]);
        }
    } else {
        for (i = 0; i < 3; i++) {
            d1 = (Float)(next->key[i] - key->key[i]);
            d0 = (Float)(key->key[i] - before->key[i]);
            d2 = (Float)(after->key[i] - next->key[i]);
            tangent1 = (1.0F - left) * d1 / span + left * d0 / preceding;
            tangent2 = (1.0F - right) * d1 / span + right * d2 / following;
            control1 = (Float)key->key[i] + tangent1 * third;
            control2 = (Float)next->key[i] - third * tangent2;
            out[i] = (s3 * (Float)key->key[i] + w1 * control1 + control2 * w2 +
                      t3 * (Float)next->key[i]);
        }
    }
}

void njCnkBezierMotionA(NJS_MKEY_A *keys, Uint32 index, Uint32 nb, Angle *out)
{
    NJS_MKEY_A *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    NJS_MKEY_A *after = &keys[(index + 2) % nb];
    Float following, preceding, span;
    Float t, t2, t3, s, s2, s3;
    Float left, right, third, w1, w2;
    Float d0, d1, d2, tangent1, tangent2, control1, control2;
    Uint32 i;

    span = (Float)next->keyframe - (Float)key->keyframe;
    if (span <= 0.0F) {
        span = 1.0F;
    }
    following = (Float)after->keyframe - (Float)next->keyframe;
    if (following <= 0.0F) {
        following = 1.0F;
    }
    preceding = (Float)key->keyframe - (Float)before->keyframe;
    if (preceding <= 0.0F) {
        preceding = 1.0F;
    }
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) / span;
    third = span * THIRD;
    right = span / (span + following);
    left = span / (span + preceding);
    s = 1.0F - t;
    t2 = t * t;
    s2 = s * s;
    t3 = t * t2;
    s3 = s * s2;
    w1 = t * s2 * 3.0F;
    w2 = t2 * s * 3.0F;
    if (index == nb - 2) {
        for (i = 0; i < 3; i++) {
            d1 = (Float)(next->key[i] - key->key[i]);
            d0 = (Float)(key->key[i] - before->key[i]);
            tangent1 = (1.0F - left) * d1 / span + left * d0 / preceding;
            tangent2 = (1.0F + left) * d1 / span - left * d0 / preceding;
            control1 = (Float)key->key[i] + tangent1 * third;
            control2 = (Float)next->key[i] - third * tangent2;
            out[i] = (Angle)(s3 * (Float)key->key[i] + w1 * control1 +
                             control2 * w2 + t3 * (Float)next->key[i]);
        }
    } else if (index == 0) {
        for (i = 0; i < 3; i++) {
            d1 = (Float)(next->key[i] - key->key[i]);
            d2 = (Float)(after->key[i] - next->key[i]);
            tangent1 = (1.0F + right) * d1 / span - right * d2 / following;
            tangent2 = (1.0F - right) * d1 / span + right * d2 / following;
            control1 = (Float)key->key[i] + tangent1 * third;
            control2 = (Float)next->key[i] - third * tangent2;
            out[i] = (Angle)(s3 * (Float)key->key[i] + w1 * control1 +
                             control2 * w2 + t3 * (Float)next->key[i]);
        }
    } else {
        for (i = 0; i < 3; i++) {
            d1 = (Float)(next->key[i] - key->key[i]);
            d0 = (Float)(key->key[i] - before->key[i]);
            d2 = (Float)(after->key[i] - next->key[i]);
            tangent1 = (1.0F - left) * d1 / span + left * d0 / preceding;
            tangent2 = (1.0F - right) * d1 / span + right * d2 / following;
            control1 = (Float)key->key[i] + tangent1 * third;
            control2 = (Float)next->key[i] - third * tangent2;
            out[i] = (Angle)(s3 * (Float)key->key[i] + w1 * control1 +
                             control2 * w2 + t3 * (Float)next->key[i]);
        }
    }
}

/* the njCnkMotionInt steps apply their factor to the current matrix. they
 * interpolate from the last key at or before _nj_motion_data_info_.frame. a
 * factor whose keys are null applies the node's own value instead. either way,
 * the step moves factor on to the next */
void njCnkMotionIntTranslate(NJS_CNK_OBJECT *object)
{
    NJS_MKEY_F *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_f_func_(keys, lower, nb, value);
        njTranslateEx((NJS_VECTOR *)value);
    } else {
        njTranslateEx((NJS_VECTOR *)object->pos);
    }
    _nj_motion_data_info_.factor++;
}

void njCnkMotionIntScale(NJS_CNK_OBJECT *object)
{
    NJS_MKEY_F *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_f_func_(keys, lower, nb, value);
        njScaleEx((NJS_VECTOR *)value);
    } else {
        njScaleEx((NJS_VECTOR *)object->scl);
    }
    _nj_motion_data_info_.factor++;
}

void njCnkMotionIntRotateXYZ(NJS_CNK_OBJECT *object)
{
    NJS_MKEY_A *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Angle value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_a_func_(keys, lower, nb, value);
        njRotateEx(value, 0);
    } else {
        njRotateEx(object->ang, 0);
    }
    _nj_motion_data_info_.factor++;
}

void njCnkMotionIntRotateZXY(NJS_CNK_OBJECT *object)
{
    NJS_MKEY_A *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Angle value[3];

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        _nj_motion_int_a_func_(keys, lower, nb, value);
        njRotateEx(value, 1);
    } else {
        njRotateEx(object->ang, 1);
    }
    _nj_motion_data_info_.factor++;
}

void njCnkMotionIntQuaternion(NJS_CNK_OBJECT *object)
{
    NJS_MKEY_QUAT *keys;
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    NJS_QUATERNION value;

    keys = _nj_motion_data_info_.p[_nj_motion_data_info_.factor];
    if (keys) {
        nb = _nj_motion_data_info_.nb[_nj_motion_data_info_.factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_motion_data_info_.frame;
        while (upper - lower > 1) {
            middle = (lower + upper) >> 1;
            if (frame >= keys[middle].keyframe) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
        njCnkLinearMotionQ(keys, lower, nb, (Float *)&value);
        njQuaternionEx(&value);
    } else {
        njRotateEx(object->ang, object->evalflags & NJD_EVAL_ZXY_ANG);
    }
    _nj_motion_data_info_.factor++;
}

void njCnkMotionObjTranslate(NJS_CNK_OBJECT *object)
{
    njTranslateEx((NJS_VECTOR *)object->pos);
}

void njCnkMotionObjRotateXYZ(NJS_CNK_OBJECT *object)
{
    njRotateEx(object->ang, 0);
}

void njCnkMotionObjRotateZXY(NJS_CNK_OBJECT *object)
{
    njRotateEx(object->ang, 1);
}

void njCnkMotionObjRotate(NJS_CNK_OBJECT *object)
{
    njRotateEx(object->ang, object->evalflags & NJD_EVAL_ZXY_ANG);
}

void njCnkMotionObjScale(NJS_CNK_OBJECT *object)
{
    njScaleEx((NJS_VECTOR *)object->scl);
}

/* the data steps, one for each factor count. each applies the node's pose from
 * its NJS_MDATA record, then moves mdata on to the next node's.
 * njCnkMotionData0 reads no record */
void njCnkMotionData0(NJS_CNK_OBJECT *object)
{
    _nj_cnk_motion_translate_(object);
    _nj_cnk_motion_rotate_(object);
    _nj_cnk_motion_scale_(object);
}

void njCnkMotionData1(NJS_CNK_OBJECT *object)
{
    NJS_MDATA1 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_cnk_motion_translate_(object);
    _nj_cnk_motion_rotate_(object);
    _nj_cnk_motion_scale_(object);
    entry++;
    _nj_motion_data_info_.mdata = entry;
}

void njCnkMotionData2(NJS_CNK_OBJECT *object)
{
    NJS_MDATA2 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_cnk_motion_translate_(object);
    _nj_cnk_motion_rotate_(object);
    _nj_cnk_motion_scale_(object);
    entry++;
    _nj_motion_data_info_.mdata = entry;
}

void njCnkMotionData3(NJS_CNK_OBJECT *object)
{
    NJS_MDATA3 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_cnk_motion_translate_(object);
    _nj_cnk_motion_rotate_(object);
    _nj_cnk_motion_scale_(object);
    entry++;
    _nj_motion_data_info_.mdata = entry;
}

void njCnkMotionData4(NJS_CNK_OBJECT *object)
{
    NJS_MDATA4 *entry = _nj_motion_data_info_.mdata;

    _nj_motion_data_info_.p = entry->p;
    _nj_motion_data_info_.nb = entry->nb;
    _nj_motion_data_info_.factor = 0;
    _nj_cnk_motion_translate_(object);
    _nj_cnk_motion_rotate_(object);
    _nj_cnk_motion_scale_(object);
    entry++;
    _nj_motion_data_info_.mdata = entry;
}

void njCnkSetMotionCallback(CnkNodeStep callback)
{
    _nj_cnk_motion_callback_ = callback;
}

void njCnkLinearMotionAOld(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                           Angle *out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    Float t;
    Float s;
    /* x, y and z are the next key's angles. each moves a turn toward key
     * index's where the two differ by more than half a turn. one move takes the
     * shorter way only for differences under a turn and a half */
    Angle x;
    Angle y;
    Angle z;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    x = next->key[0] - key->key[0];
    if (x > HALF_TURN) {
        x -= TURN;
    } else if (x < -HALF_TURN) {
        x += TURN;
    }
    x += key->key[0];
    y = next->key[1] - key->key[1];
    if (y > HALF_TURN) {
        y -= TURN;
    } else if (y < -HALF_TURN) {
        y += TURN;
    }
    y += key->key[1];
    z = next->key[2] - key->key[2];
    if (z > HALF_TURN) {
        z -= TURN;
    } else if (z < -HALF_TURN) {
        z += TURN;
    }
    z += key->key[2];
    out[0] = (Angle)(((Float)key->key[0] * s) + ((Float)x * t));
    out[1] = (Angle)(((Float)key->key[1] * s) + ((Float)y * t));
    out[2] = (Angle)(((Float)key->key[2] * s) + ((Float)z * t));
}

/* njCnkBezierMotionA, but each difference between neighboring keys first moves
 * a turn toward (-HALF_TURN, HALF_TURN] if it lies outside. the next key's
 * angle moves with its difference */
void njCnkBezierMotionAOld(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                           Angle *out)
{
    NJS_MKEY_A *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_A *key = &keys[index];
    NJS_MKEY_A *next = &keys[(index + 1) % nb];
    NJS_MKEY_A *after = &keys[(index + 2) % nb];
    Float following, preceding, span;
    Float t, t2, t3, s, s2, s3;
    Float left, right, third, w1, w2;
    Float d0, d1, d2, v1, v2, tangent1, tangent2, control1, control2;
    Uint32 i;

    span = (Float)next->keyframe - (Float)key->keyframe;
    if (span <= 0.0F) {
        span = 1.0F;
    }
    following = (Float)after->keyframe - (Float)next->keyframe;
    if (following <= 0.0F) {
        following = 1.0F;
    }
    preceding = (Float)key->keyframe - (Float)before->keyframe;
    if (preceding <= 0.0F) {
        preceding = 1.0F;
    }
    t = (_nj_motion_data_info_.frame - (Float)key->keyframe) / span;
    third = span * THIRD;
    right = span / (span + following);
    left = span / (span + preceding);
    s = 1.0F - t;
    t2 = t * t;
    s2 = s * s;
    t3 = t * t2;
    s3 = s * s2;
    w1 = t * s2 * 3.0F;
    w2 = t2 * s * 3.0F;
    if (index == nb - 2) {
        for (i = 0; i < 3; i++) {
            v1 = (Float)key->key[i];
            v2 = (Float)next->key[i];
            d1 = v2 - v1;
            d0 = (Float)(key->key[i] - before->key[i]);
            if (d1 > HALF_TURN) {
                d1 -= TURN;
            } else if (d1 <= -HALF_TURN) {
                d1 += TURN;
            }
            v2 = d1 + v1;
            if (d0 > HALF_TURN) {
                d0 -= TURN;
            } else if (d0 <= -HALF_TURN) {
                d0 += TURN;
            }
            tangent1 = (1.0F - left) * d1 / span + left * d0 / preceding;
            tangent2 = (1.0F + left) * d1 / span - left * d0 / preceding;
            control1 = v1 + tangent1 * third;
            control2 = v2 - third * tangent2;
            out[i] = (Angle)(s3 * v1 + w1 * control1 + control2 * w2 + t3 * v2);
        }
    } else if (index == 0) {
        for (i = 0; i < 3; i++) {
            v1 = (Float)key->key[i];
            v2 = (Float)next->key[i];
            d1 = v2 - v1;
            d2 = (Float)(after->key[i] - next->key[i]);
            if (d1 > HALF_TURN) {
                d1 -= TURN;
            } else if (d1 <= -HALF_TURN) {
                d1 += TURN;
            }
            v2 = d1 + v1;
            if (d2 > HALF_TURN) {
                d2 -= TURN;
            } else if (d2 <= -HALF_TURN) {
                d2 += TURN;
            }
            tangent1 = (1.0F + right) * d1 / span - right * d2 / following;
            tangent2 = (1.0F - right) * d1 / span + right * d2 / following;
            control1 = v1 + tangent1 * third;
            control2 = v2 - third * tangent2;
            out[i] = (Angle)(s3 * v1 + w1 * control1 + control2 * w2 + t3 * v2);
        }
    } else {
        for (i = 0; i < 3; i++) {
            v1 = (Float)key->key[i];
            v2 = (Float)next->key[i];
            d1 = v2 - v1;
            d0 = (Float)(key->key[i] - before->key[i]);
            d2 = (Float)(after->key[i] - next->key[i]);
            if (d1 > HALF_TURN) {
                d1 -= TURN;
            } else if (d1 <= -HALF_TURN) {
                d1 += TURN;
            }
            v2 = d1 + v1;
            if (d0 > HALF_TURN) {
                d0 -= TURN;
            } else if (d0 <= -HALF_TURN) {
                d0 += TURN;
            }
            if (d2 > HALF_TURN) {
                d2 -= TURN;
            } else if (d2 <= -HALF_TURN) {
                d2 += TURN;
            }
            tangent1 = (1.0F - left) * d1 / span + left * d0 / preceding;
            tangent2 = (1.0F - right) * d1 / span + right * d2 / following;
            control1 = v1 + tangent1 * third;
            control2 = v2 - third * tangent2;
            out[i] = (Angle)(s3 * v1 + w1 * control1 + control2 * w2 + t3 * v2);
        }
    }
}
