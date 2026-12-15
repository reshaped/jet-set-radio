/* a motion evaluated one chunk node at a time. njSetCnkCurrentMotion makes a
 * motion and frame current, and picks each factor's step. a frame at or past
 * the motion's nbFrame leaves the current motion as it was. a Transform
 * function applies the node's whole pose and moves on to the next node's
 * record. the others apply or get one factor of the record, and
 * njSetCnkNextMotionNode moves on */
#include "ninja/njcnkmotion.h"

void njSetCnkCurrentMotion(NJS_MOTION *motion, Float frame)
{
    START_MOTION(motion, frame)
    if (_nj_mot_data_type_ & NJD_MTYPE_POS_0) {
        _nj_cnk_motion_translate_ = njCnkMotionIntTranslate;
    } else {
        _nj_cnk_motion_translate_ = njCnkMotionObjTranslate;
    }
    /* NJD_MTYPE_ANG_1 leaves _nj_cnk_motion_rotate_qua_ as it was, and
     * NJD_MTYPE_QUAT_1 leaves the other two rotations */
    if (_nj_mot_data_type_ & NJD_MTYPE_ANG_1) {
        _nj_cnk_motion_rotate_zxy_ = njCnkMotionIntRotateZXY;
        _nj_cnk_motion_rotate_ = njCnkMotionIntRotateXYZ;
    } else if (_nj_mot_data_type_ & NJD_MTYPE_QUAT_1) {
        _nj_cnk_motion_rotate_qua_ = njCnkMotionIntQuaternion;
    } else {
        _nj_cnk_motion_rotate_zxy_ = njCnkMotionObjRotateZXY;
        _nj_cnk_motion_rotate_ = njCnkMotionObjRotateXYZ;
        _nj_cnk_motion_rotate_qua_ = njCnkMotionObjRotate;
    }
    if (_nj_mot_data_type_ & NJD_MTYPE_SCL_2) {
        _nj_cnk_motion_scale_ = njCnkMotionIntScale;
    } else {
        _nj_cnk_motion_scale_ = njCnkMotionObjScale;
    }
}

#define POSE(rotate)                                                           \
    _nj_cnk_motion_translate_(object);                                         \
    rotate(object);                                                            \
    _nj_cnk_motion_scale_(object);

#define LOAD_KEYS(count)                                                       \
    NJS_MDATA##count *entry = _nj_motion_data_info_.mdata;                     \
    _nj_motion_data_info_.p = &entry->p[0];                                    \
    _nj_motion_data_info_.nb = &entry->nb[0];

#define TRANSFORM_CASE(count, rotate)                                          \
    case count: {                                                              \
        LOAD_KEYS(count)                                                       \
        _nj_motion_data_info_.factor = 0;                                      \
        POSE(rotate)                                                           \
        entry++;                                                               \
        _nj_motion_data_info_.mdata = entry;                                   \
    } break;

#define TRANSFORM(rotate)                                                      \
    _nj_motion_int_f_func_ = _nj_cnk_motion_int_f_func_table_[spline_flag];    \
    _nj_motion_int_a_func_ = _nj_cnk_motion_int_a_func_table_[spline_flag];    \
    _nj_motion_data_info_.m = m;                                               \
    switch (_nj_mot_data_cnt_) {                                               \
    case 0:                                                                    \
        POSE(rotate)                                                           \
        break;                                                                 \
        TRANSFORM_CASE(1, rotate)                                              \
        TRANSFORM_CASE(2, rotate)                                              \
        TRANSFORM_CASE(3, rotate)                                              \
        TRANSFORM_CASE(4, rotate)                                              \
    }                                                                          \
    if (_nj_motion_data_info_.m) {                                             \
        njMultiMatrix(NULL, _nj_motion_data_info_.m);                          \
    }

void njCnkMotionTransform(NJS_MATRIX *m, NJS_CNK_OBJECT *object,
                          Int spline_flag)
{
    TRANSFORM(_nj_cnk_motion_rotate_)
}

void njCnkMotionTransformZXY(NJS_MATRIX *m, NJS_CNK_OBJECT *object,
                             Int spline_flag)
{
    TRANSFORM(_nj_cnk_motion_rotate_zxy_)
}

void njCnkMotionTransformQuaternion(NJS_MATRIX *m, NJS_CNK_OBJECT *object,
                                    Int spline_flag){
    TRANSFORM(_nj_cnk_motion_rotate_qua_)}

#define SELECT_KEYS()                                                          \
    switch (_nj_mot_data_cnt_) {                                               \
    case 1: {                                                                  \
        LOAD_KEYS(1)                                                           \
    } break;                                                                   \
    case 2: {                                                                  \
        LOAD_KEYS(2)                                                           \
    } break;                                                                   \
    case 3: {                                                                  \
        LOAD_KEYS(3)                                                           \
    } break;                                                                   \
    case 4: {                                                                  \
        LOAD_KEYS(4)                                                           \
    } break;                                                                   \
    }

void njCnkMotionTranslate(NJS_MATRIX *m, NJS_CNK_OBJECT *object,
                          Int spline_flag)
{
    _nj_motion_int_f_func_ = _nj_cnk_motion_int_f_func_table_[spline_flag];
    _nj_motion_data_info_.factor = 0;
    _nj_motion_data_info_.m = m;
    SELECT_KEYS()
    _nj_cnk_motion_translate_(object);
}

void njCnkMotionRotateXYZ(NJS_MATRIX *m, NJS_CNK_OBJECT *object,
                          Int spline_flag)
{
    _nj_motion_int_a_func_ = _nj_cnk_motion_int_a_func_table_[spline_flag];
    _nj_motion_data_info_.factor =
        (_nj_mot_data_type_ & NJD_MTYPE_POS_0) ? 1 : 0;
    _nj_motion_data_info_.m = m;
    SELECT_KEYS()
    _nj_cnk_motion_rotate_(object);
}

void njCnkMotionRotateZXY(NJS_MATRIX *m, NJS_CNK_OBJECT *object,
                          Int spline_flag)
{
    _nj_motion_int_a_func_ = _nj_cnk_motion_int_a_func_table_[spline_flag];
    _nj_motion_data_info_.factor =
        (_nj_mot_data_type_ & NJD_MTYPE_POS_0) ? 1 : 0;
    _nj_motion_data_info_.m = m;
    SELECT_KEYS()
    _nj_cnk_motion_rotate_zxy_(object);
}

void njCnkMotionQuaternion(NJS_MATRIX *m, NJS_CNK_OBJECT *object,
                           Int spline_flag)
{
    _nj_motion_data_info_.factor =
        (_nj_mot_data_type_ & NJD_MTYPE_POS_0) ? 1 : 0;
    _nj_motion_data_info_.m = m;
    SELECT_KEYS()
    _nj_cnk_motion_rotate_qua_(object);
}

void njCnkMotionScale(NJS_MATRIX *m, NJS_CNK_OBJECT *object, Int spline_flag)
{
    _nj_motion_int_f_func_ = _nj_cnk_motion_int_f_func_table_[spline_flag];
    _nj_motion_data_info_.factor = 0;
    _nj_motion_data_info_.m = m;
    if (_nj_mot_data_type_ & NJD_MTYPE_POS_0) {
        _nj_motion_data_info_.factor++;
    }
    if (_nj_mot_data_type_ & NJD_MTYPE_ANG_1) {
        _nj_motion_data_info_.factor++;
    }
    if (_nj_mot_data_type_ & NJD_MTYPE_QUAT_1) {
        _nj_motion_data_info_.factor++;
    }
    SELECT_KEYS()
    _nj_cnk_motion_scale_(object);
}

/* keys and nb become the keys and key count of factor index in the current
 * node's record. lower becomes the last key at or before the frame. the motion
 * must hold that factor, with keys: nothing here tests either */
#define FIND_KEY(type, index)                                                  \
    type *keys;                                                                \
    Uint32 nb;                                                                 \
    Uint32 frame;                                                              \
    Uint32 lower;                                                              \
    Uint32 upper;                                                              \
    Uint32 middle;                                                             \
    SELECT_KEYS()                                                              \
    keys = _nj_motion_data_info_.p[index];                                     \
    nb = _nj_motion_data_info_.nb[index];                                      \
    lower = 0;                                                                 \
    upper = nb;                                                                \
    frame = (Uint32)_nj_motion_data_info_.frame;                               \
    while (upper - lower > 1) {                                                \
        middle = (lower + upper) >> 1;                                         \
        if (frame >= keys[middle].keyframe) {                                  \
            lower = middle;                                                    \
        } else {                                                               \
            upper = middle;                                                    \
        }                                                                      \
    }

void njGetCnkMotionTranslate(Float *pos, Int spline_flag)
{
    FIND_KEY(NJS_MKEY_F, 0)
    _nj_cnk_motion_int_f_func_table_[spline_flag](keys, lower, nb, pos);
}

void njGetCnkMotionRotate(Angle *ang, Int spline_flag)
{
    Uint32 factor = 0;
    if (_nj_mot_data_type_ & NJD_MTYPE_POS_0) {
        factor++;
    }
    {
        FIND_KEY(NJS_MKEY_A, factor)
        _nj_cnk_motion_int_a_func_table_[spline_flag](keys, lower, nb, ang);
    }
}

void njGetCnkMotionQuaternion(NJS_QUATERNION *qua, Int spline_flag)
{
    Uint32 factor = 0;
    if (_nj_mot_data_type_ & NJD_MTYPE_POS_0) {
        factor++;
    }
    {
        FIND_KEY(NJS_MKEY_QUAT, factor)
        njCnkLinearMotionQ(keys, lower, nb, (Float *)qua);
    }
}

void njGetCnkMotionScale(Float *scl, Int spline_flag)
{
    Uint32 factor = 0;
    if (_nj_mot_data_type_ & NJD_MTYPE_POS_0) {
        factor++;
    }
    if (_nj_mot_data_type_ & NJD_MTYPE_ANG_1) {
        factor++;
    }
    if (_nj_mot_data_type_ & NJD_MTYPE_QUAT_1) {
        factor++;
    }
    {
        FIND_KEY(NJS_MKEY_F, factor)
        _nj_cnk_motion_int_f_func_table_[spline_flag](keys, lower, nb, scl);
    }
}

/* move to the next node's record, then multiply the current matrix by
 * _nj_motion_data_info_.m unless it is null */
void njSetCnkNextMotionNode(void)
{
    switch (_nj_mot_data_cnt_) {
    case 1:
        _nj_motion_data_info_.mdata =
            (NJS_MDATA1 *)_nj_motion_data_info_.mdata + 1;
        break;
    case 2:
        _nj_motion_data_info_.mdata =
            (NJS_MDATA2 *)_nj_motion_data_info_.mdata + 1;
        break;
    case 3:
        _nj_motion_data_info_.mdata =
            (NJS_MDATA3 *)_nj_motion_data_info_.mdata + 1;
        break;
    case 4:
        _nj_motion_data_info_.mdata =
            (NJS_MDATA4 *)_nj_motion_data_info_.mdata + 1;
        break;
    }
    if (_nj_motion_data_info_.m) {
        njMultiMatrix(NULL, _nj_motion_data_info_.m);
    }
}
