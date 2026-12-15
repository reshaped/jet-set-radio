/* the Easy motion draws interpolate linearly, whatever a motion's
 * NJD_MTYPE_MASK bits ask */
#define DRAW_MODEL _njCnkEasyDrawModel
#include "ninja/njcnkdraw.h"

void njCnkEasyDrawMotion(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                         Float frame)
{
    START_MOTION(motion, frame)
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ = njCnkLinearMotionF;
    _nj_motion_int_a_func_ = njCnkLinearMotionA;
    njGetkmPointer();
    draw_motion_tree(object);
    njSetkmPointer();
}

void njCnkEasyDrawShapeMotion(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                              NJS_MOTION *shape, Float frame)
{
    START_MOTION(motion, frame)
    START_SHAPE(shape, frame)
    _nj_cnk_shape_ = njCnkEasyShapeLinearPoint;
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ = njCnkLinearMotionF;
    _nj_motion_int_a_func_ = njCnkLinearMotionA;
    _nj_cnk_draw_model_ = DRAW_MODEL;
    njGetkmPointer();
    draw_shape_tree(object);
    njSetkmPointer();
}

void njCnkEasyDrawMotionOld(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                            Float frame)
{
    START_MOTION(motion, frame)
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ = njCnkLinearMotionF;
    _nj_motion_int_a_func_ = njCnkLinearMotionAOld;
    njGetkmPointer();
    draw_motion_tree(object);
    njSetkmPointer();
}

void njCnkEasyDrawShapeMotionOld(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                                 NJS_MOTION *shape, Float frame)
{
    START_MOTION(motion, frame)
    START_SHAPE(shape, frame)
    _nj_cnk_shape_ = njCnkEasyShapeLinearPoint;
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ = njCnkLinearMotionF;
    _nj_motion_int_a_func_ = njCnkLinearMotionAOld;
    _nj_cnk_draw_model_ = DRAW_MODEL;
    njGetkmPointer();
    draw_shape_tree(object);
    njSetkmPointer();
}
