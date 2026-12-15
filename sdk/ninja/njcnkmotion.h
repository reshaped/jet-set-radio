#ifndef NJCNKMOTION_H
#define NJCNKMOTION_H

#include <ninja.h>
#include <sg_xpt.h>

#define NJD_MTYPE_QUAT_1 0x2000

typedef struct {
    Sint32 *vlist;
    Sint16 *plist;
    NJS_POINT3 center;
    Float r;
} NJS_CNK_MODEL;

/* a node of an object tree. _njCnkDrawObject and its easy, simple and modifier
 * kin read the root without a null test. they read the model of each node
 * without NJD_EVAL_HIDE the same way. they descend into child unless
 * NJD_EVAL_BREAK is set, so a leaf must set it. the motion draws test model and
 * child for null instead. a null sibling ends a node's list */
typedef struct cnkobj {
    Uint32 evalflags;
    NJS_CNK_MODEL *model;
    Float pos[3];
    Angle ang[3];
    Float scl[3];
    struct cnkobj *child;
    struct cnkobj *sibling;
} NJS_CNK_OBJECT;

typedef struct {
    Float re;
    Float im[3];
} NJS_QUATERNION;

#if defined(DREAMCAST) && defined(NONMATCHING)
/* set XMTRX, the current matrix, to R * XMTRX. R is the rotation of the unit
 * quaternion q */
void njQuaternionEx(NJS_QUATERNION *q);
ZAM_INLINE void zam_njQuaternionEx(NJS_QUATERNION *q)
{
    shz_xmtrx_rotate_quat(shz_quat_init(q->re, q->im[0], q->im[1], q->im[2]));
}
ZAM_ASSERT_COMPATIBLE(njQuaternionEx);
#define njQuaternionEx(q) zam_njQuaternionEx(q)
#endif

typedef struct {
    Uint32 keyframe;
    Float key[4];
} NJS_MKEY_QUAT;

#ifndef NINJA_ZAM_H
Bool njPushMatrixEx(void);
Bool njPopMatrixEx(void);
void njTranslateEx(NJS_VECTOR *v);
void njRotateEx(Angle *ang, Sint32 order);
void njScaleEx(NJS_VECTOR *v);
#endif
Int _njCnkEasyDrawModel(NJS_CNK_MODEL *model);
Int _njCnkSimpleDrawModel(NJS_CNK_MODEL *model);

typedef void (*CnkNodeStep)(NJS_CNK_OBJECT *object);
extern CnkNodeStep _nj_cnk_motion_data_func_;
extern CnkNodeStep _nj_cnk_motion_data_func_table_[5];
extern CnkNodeStep _nj_cnk_motion_translate_;
extern CnkNodeStep _nj_cnk_motion_rotate_;
extern CnkNodeStep _nj_cnk_motion_rotate_qua_;
extern CnkNodeStep _nj_cnk_motion_scale_;
extern CnkNodeStep _nj_cnk_motion_rotate_zxy_;
extern CnkNodeStep _nj_cnk_motion_callback_;
extern Int (*_nj_cnk_draw_model_)(NJS_CNK_MODEL *model);
extern CnkNodeStep _nj_cnk_shape_data_func_;
extern CnkNodeStep _nj_cnk_shape_;
extern CnkNodeStep _nj_cnk_s_shape_int_func_table_[2];
extern Int _nj_cnk_shape_init_flag_;
extern CnkNodeStep _nj_cnk_shape_data_func_table_[4];

void njCnkMotionObjTranslate(NJS_CNK_OBJECT *object);
void njCnkMotionObjRotateXYZ(NJS_CNK_OBJECT *object);
void njCnkMotionObjRotateZXY(NJS_CNK_OBJECT *object);
void njCnkMotionObjScale(NJS_CNK_OBJECT *object);
void njCnkMotionIntTranslate(NJS_CNK_OBJECT *object);
void njCnkMotionIntRotateXYZ(NJS_CNK_OBJECT *object);
void njCnkMotionIntRotateZXY(NJS_CNK_OBJECT *object);
void njCnkMotionIntQuaternion(NJS_CNK_OBJECT *object);
void njCnkMotionIntScale(NJS_CNK_OBJECT *object);
void njCnkEasyShapeLinearPoint(NJS_CNK_OBJECT *object);

void njCnkMotionObjRotate(NJS_CNK_OBJECT *object);
void njCnkLinearMotionQ(NJS_MKEY_QUAT *keys, Uint32 index, Uint32 nb, Float *q);

typedef void CnkFloatInterp(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                            Float *out);
typedef void CnkAngleInterp(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                            Angle *out);
extern CnkFloatInterp *_nj_cnk_motion_int_f_func_table_[2];
extern CnkAngleInterp *_nj_cnk_motion_int_a_func_table_[2];
extern CnkAngleInterp *_nj_cnk_motion_int_a_func_table_old_[2];
CnkFloatInterp njCnkLinearMotionF;
CnkAngleInterp njCnkLinearMotionA;
CnkAngleInterp njCnkLinearMotionAOld;

/* set the motion state for motion at motion_frame. for a frame at or past
 * motion's nbFrame, START_MOTION returns from the caller before any state is
 * set. a null motion sets the data count and type to 0. SELECT_STEPS then moves
 * each node by its own pos, ang and scl */
#define START_MOTION(motion, motion_frame)                                     \
    if (motion) {                                                              \
        if ((motion_frame) >= (Float)(motion)->nbFrame) {                      \
            return;                                                            \
        }                                                                      \
        _nj_mot_data_cnt_ = (motion)->inp_fn & ~NJD_MTYPE_MASK;                \
        _nj_mot_spline_cnt_ = ((motion)->inp_fn & NJD_MTYPE_MASK) > 0;         \
        _nj_mot_data_type_ = (motion)->type;                                   \
        _nj_motion_data_info_.mdata = (motion)->mdata;                         \
        _nj_motion_data_info_.nbFrame = (motion)->nbFrame;                     \
    } else {                                                                   \
        _nj_mot_data_cnt_ = 0;                                                 \
        _nj_mot_spline_cnt_ = 0;                                               \
        _nj_mot_data_type_ = 0;                                                \
    }                                                                          \
    _nj_motion_data_info_.frame = (motion_frame);                              \
    _nj_motion_data_info_.factor = 0;                                          \
    _nj_motion_data_info_.m = 0;

#endif
