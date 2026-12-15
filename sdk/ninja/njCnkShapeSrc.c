/* chunk shape motions: the keys around a frame, their interpolations, and the
 * step over each node's record */
#include <machine.h>
#include "ninja/njcnkshape.h"

#define MIN_LENGTH2 0.00001F

typedef struct {
    Uint32 keyframe;
    Uint32 key;
} NJS_MKEY_UI32;

Int (*_nj_cnk_draw_model_)(NJS_CNK_MODEL *model);
CnkNodeStep _nj_cnk_shape_data_func_;
CnkNodeStep _nj_cnk_shape_;
Int _nj_cnk_shape_nextstep_;
Int _nj_cnk_shape_v_ini_;
Int _nj_cnk_shape_n_ini_;
Int _nj_cnk_shape_c_ini_;

void njCnkShapeData0(NJS_CNK_OBJECT *object);
void njCnkShapeData1(NJS_CNK_OBJECT *object);
void njCnkShapeData2(NJS_CNK_OBJECT *object);
void njCnkShapeData3(NJS_CNK_OBJECT *object);

Int _nj_cnk_shape_init_flag_ = 0;
/* indexed by _nj_mot_shape_data_cnt_, the shape motion's factor count */
CnkNodeStep _nj_cnk_shape_data_func_table_[4] = {
    njCnkShapeData0, njCnkShapeData1, njCnkShapeData2, njCnkShapeData3};

/* njCnkGetSplineKFdata and the linear functions below write the keys around
 * index to out, wrapping at nb. the spline takes four, from the key before
 * index, and a linear one two, from index. each returns how far the shape
 * motion's frame is past the key at index. its unit is the span to the next
 * key. where that key's frame isn't later, its unit is a frame */
Float njCnkGetSplineKFdata(NJS_MKEY_P *keys, Uint32 index, Uint32 nb,
                           void **out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_P *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_P *key = &keys[index];
    NJS_MKEY_P *next = &keys[(index + 1) % nb];
    NJS_MKEY_P *after = &keys[(index + 2) % nb];
    Float t;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_shape_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    out[0] = before->key;
    out[1] = key->key;
    out[2] = next->key;
    out[3] = after->key;
    return t;
}

Float njCnkGetLinearKFdata(NJS_MKEY_P *keys, Uint32 index, Uint32 nb,
                           void **out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_P *key = &keys[index];
    NJS_MKEY_P *next = &keys[(index + 1) % nb];
    Float t;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_shape_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    out[0] = key->key;
    out[1] = next->key;
    return t;
}

Float njCnkGetLinearKFdataU(NJS_MKEY_UI32 *keys, Uint32 index, Uint32 nb,
                            Uint32 *out)
{
    Float divisor[2] = {1.0F, 1.0F};
    NJS_MKEY_UI32 *key = &keys[index];
    NJS_MKEY_UI32 *next = &keys[(index + 1) % nb];
    Float t;

    divisor[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_shape_data_info_.frame - (Float)key->keyframe) /
        divisor[(Sint32)(next->keyframe - key->keyframe) > 0];
    out[0] = key->key;
    out[1] = next->key;
    return t;
}

void njCnkInterpolatesColor(Uint32 *p1, Uint32 *p2, Uint32 *out, Float rate)
{
    Uint32 a, r, g, b;

    a = (Uint32)((Float)((*p1 >> 24) & 255) * (1.0F - rate) +
                 (Float)((*p2 >> 24) & 255) * rate);
    r = (Uint32)((Float)((*p1 >> 16) & 255) * (1.0F - rate) +
                 (Float)((*p2 >> 16) & 255) * rate);
    g = (Uint32)((Float)((*p1 >> 8) & 255) * (1.0F - rate) +
                 (Float)((*p2 >> 8) & 255) * rate);
    b = (Uint32)((Float)(*p1 & 255) * (1.0F - rate) +
                 (Float)(*p2 & 255) * rate);
    *out = ((a & 255) << 24) | ((r & 255) << 16) | ((g & 255) << 8) | (b & 255);
}

void njCnkInterpolatesF3(NJS_POINT3 *p1, NJS_POINT3 *p2, NJS_POINT3 *out,
                         Float rate)
{
    Float s = 1.0F - rate;

    out->x = (s * p1->x) + (p2->x * rate);
    out->y = (p1->y * s) + (p2->y * rate);
    out->z = (p1->z * s) + (p2->z * rate);
}

void njCnkInterpolatesNormal(NJS_VECTOR *v1, NJS_VECTOR *v2, Float *out,
                             Float rate)
{
    Float s = 1.0F - rate;
    Float length2;
    Float scale;

    out[0] = (s * v1->x) + (v2->x * rate);
    out[1] = (v1->y * s) + (v2->y * rate);
    out[2] = (v1->z * s) + (v2->z * rate);
    length2 = (out[0] * out[0]) + (out[1] * out[1]) + (out[2] * out[2]);
    if (length2 > MIN_LENGTH2) {
        scale = _builtin_fsrra(length2); /* 1 / the length */
        out[0] *= scale;
        out[1] *= scale;
        out[2] *= scale;
    } else {
        out[0] = 0.0F;
        out[1] = 0.0F;
        out[2] = 1.0F;
    }
}

void njCnkInterpolatesSF3(NJS_POINT3 *p0, NJS_POINT3 *p1, NJS_POINT3 *p2,
                          NJS_POINT3 *p3, Float t, NJS_POINT3 *out)
{
    Float t2 = t * t;
    Float t3 = t * t2;
    /* the Catmull-Rom weights of p0, p1, p2 and p3 */
    Float w0 = ((2.0F * t2) - t - t3) * 0.5F;
    Float w1 = (1.5F * t3) - (2.5F * t2) + 1.0F;
    Float w2 = (0.5F * t) - (1.5F * t3) + (2.0F * t2);
    Float w3 = (t3 - t2) * 0.5F;

    out->x = (p0->x * w0) + (p1->x * w1) + (p2->x * w2) + (p3->x * w3);
    out->y = (p0->y * w0) + (p1->y * w1) + (p2->y * w2) + (p3->y * w3);
    out->z = (p0->z * w0) + (p1->z * w1) + (p2->z * w2) + (p3->z * w3);
}

/* draw the node's own model, for a shape motion with no factors */
void njCnkShapeData0(NJS_CNK_OBJECT *object)
{
    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        _nj_cnk_draw_model_(object->model);
    }
}

/* with factors, point the shape state at the node's record and run the shape
 * step. a record holds a key pointer and a key count for each factor. mdata is
 * left on the next node's record */
void njCnkShapeData1(NJS_CNK_OBJECT *object)
{
    NJS_MDATA1 *entry = _nj_shape_data_info_.mdata;

    _nj_shape_data_info_.p = entry->p;
    _nj_shape_data_info_.nb = entry->nb;
    _nj_shape_data_info_.factor = 0;
    _nj_cnk_shape_(object);
    entry++;
    _nj_shape_data_info_.mdata = entry;
}

void njCnkShapeData2(NJS_CNK_OBJECT *object)
{
    NJS_MDATA2 *entry = _nj_shape_data_info_.mdata;

    _nj_shape_data_info_.p = entry->p;
    _nj_shape_data_info_.nb = entry->nb;
    _nj_shape_data_info_.factor = 0;
    _nj_cnk_shape_(object);
    entry++;
    _nj_shape_data_info_.mdata = entry;
}

void njCnkShapeData3(NJS_CNK_OBJECT *object)
{
    NJS_MDATA3 *entry = _nj_shape_data_info_.mdata;

    _nj_shape_data_info_.p = entry->p;
    _nj_shape_data_info_.nb = entry->nb;
    _nj_shape_data_info_.factor = 0;
    _nj_cnk_shape_(object);
    entry++;
    _nj_shape_data_info_.mdata = entry;
}
