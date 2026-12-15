/* the motion and shape draws that njCnkMotionE.c and njCnkMotionS.c share.
 * each defines DRAW_MODEL as its own model draw before it includes this
 * file */
#include "ninja/njcnkmotion.h"

/* START_MOTION for shape, the shape motion. for a frame at or past its nbFrame,
 * START_SHAPE returns from the caller. a null shape sets the shape's type and
 * counts to 0. the factor count then picks _nj_cnk_shape_data_func_ */
#define START_SHAPE(shape, frame)                                              \
    if (shape) {                                                               \
        if ((frame) >= (Float)(shape)->nbFrame) {                              \
            return;                                                            \
        }                                                                      \
        _nj_mot_shape_data_type_ = (shape)->type;                              \
        _nj_mot_shape_data_cnt_ = (shape)->inp_fn & ~NJD_MTYPE_MASK;           \
        _nj_mot_shape_spline_cnt_ = ((shape)->inp_fn & NJD_MTYPE_MASK) > 0;    \
        _nj_shape_data_info_.mdata = (shape)->mdata;                           \
        _nj_shape_data_info_.nbFrame = (shape)->nbFrame;                       \
        _nj_cnk_shape_init_flag_ = 0;                                          \
    } else {                                                                   \
        _nj_mot_shape_data_type_ = 0;                                          \
        _nj_mot_shape_spline_cnt_ = 0;                                         \
        _nj_mot_shape_data_cnt_ = 0;                                           \
    }                                                                          \
    _nj_shape_data_info_.frame = (frame);                                      \
    _nj_shape_data_info_.factor = 0;                                           \
    _nj_shape_data_info_.m = 0;                                                \
    _nj_cnk_shape_data_func_ =                                                 \
        _nj_cnk_shape_data_func_table_[_nj_mot_shape_data_cnt_];

/* choose the steps that move a node by the motion data. Euler angle keys
 * (NJD_MTYPE_ANG_1) win over quaternions (NJD_MTYPE_QUAT_1). object, the
 * tree's root, sets the rotation order of every node without NJD_EVAL_SKIP */
#define SELECT_STEPS(object)                                                   \
    _nj_cnk_motion_data_func_ =                                                \
        _nj_cnk_motion_data_func_table_[_nj_mot_data_cnt_];                    \
    if (_nj_mot_data_type_ & NJD_MTYPE_POS_0) {                                \
        _nj_cnk_motion_translate_ = njCnkMotionIntTranslate;                   \
    } else {                                                                   \
        _nj_cnk_motion_translate_ = njCnkMotionObjTranslate;                   \
    }                                                                          \
    if (_nj_mot_data_type_ & NJD_MTYPE_ANG_1) {                                \
        if ((object)->evalflags & NJD_EVAL_ZXY_ANG) {                          \
            _nj_cnk_motion_rotate_ = njCnkMotionIntRotateZXY;                  \
        } else {                                                               \
            _nj_cnk_motion_rotate_ = njCnkMotionIntRotateXYZ;                  \
        }                                                                      \
    } else if (_nj_mot_data_type_ & NJD_MTYPE_QUAT_1) {                        \
        _nj_cnk_motion_rotate_ = njCnkMotionIntQuaternion;                     \
    } else if ((object)->evalflags & NJD_EVAL_ZXY_ANG) {                       \
        _nj_cnk_motion_rotate_ = njCnkMotionObjRotateZXY;                      \
    } else {                                                                   \
        _nj_cnk_motion_rotate_ = njCnkMotionObjRotateXYZ;                      \
    }                                                                          \
    if (_nj_mot_data_type_ & NJD_MTYPE_SCL_2) {                                \
        _nj_cnk_motion_scale_ = njCnkMotionIntScale;                           \
    } else {                                                                   \
        _nj_cnk_motion_scale_ = njCnkMotionObjScale;                           \
    }

static void draw_motion_tree(NJS_CNK_OBJECT *object)
{
    do {
        njPushMatrixEx();
        if (!(object->evalflags & NJD_EVAL_SKIP)) {
            _nj_cnk_motion_data_func_(object);
        } else {
            njTranslateEx((NJS_VECTOR *)object->pos);
            njRotateEx(object->ang, object->evalflags & NJD_EVAL_ZXY_ANG);
            njScaleEx((NJS_VECTOR *)object->scl);
        }
        if (_nj_cnk_motion_callback_) {
            _nj_cnk_motion_callback_(object);
        }
        if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
            DRAW_MODEL(object->model);
        }
        if (object->child) {
            draw_motion_tree(object->child);
        }
        njPopMatrixEx();
        object = object->sibling;
    } while (object);
}

static void draw_shape_tree(NJS_CNK_OBJECT *object)
{
    do {
        njPushMatrixEx();
        if (!(object->evalflags & NJD_EVAL_SKIP)) {
            _nj_cnk_motion_data_func_(object);
        } else {
            njTranslateEx((NJS_VECTOR *)object->pos);
            njRotateEx(object->ang, object->evalflags & NJD_EVAL_ZXY_ANG);
            njScaleEx((NJS_VECTOR *)object->scl);
        }
        if (_nj_cnk_motion_callback_) {
            _nj_cnk_motion_callback_(object);
        }
        if (!(object->evalflags & NJD_EVAL_SHAPE_SKIP)) {
            _nj_cnk_shape_data_func_(object);
        } else if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
            DRAW_MODEL(object->model);
        }
        if (object->child) {
            draw_shape_tree(object->child);
        }
        njPopMatrixEx();
        object = object->sibling;
    } while (object);
}
