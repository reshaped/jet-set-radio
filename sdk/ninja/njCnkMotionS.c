/* the Simple motion draws take each motion's interpolation from its own
 * NJD_MTYPE_MASK bits. any bit set asks for a spline. only positions, scales
 * and shape points take one: rotations stay linear */
#define DRAW_MODEL _njCnkSimpleDrawModel
#include "ninja/njcnkdraw.h"

void njCnkSimpleDrawMotion(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                           Float frame)
{
    START_MOTION(motion, frame)
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ =
        _nj_cnk_motion_int_f_func_table_[_nj_mot_spline_cnt_];
    _nj_motion_int_a_func_ =
        _nj_cnk_motion_int_a_func_table_[_nj_mot_spline_cnt_];
    njGetkmPointer();
    draw_motion_tree(object);
    njSetkmPointer();
}

void njCnkSimpleDrawShapeMotion(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                                NJS_MOTION *shape, Float frame)
{
    START_MOTION(motion, frame)
    START_SHAPE(shape, frame)
    _nj_cnk_shape_ = _nj_cnk_s_shape_int_func_table_[_nj_mot_shape_spline_cnt_];
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ =
        _nj_cnk_motion_int_f_func_table_[_nj_mot_spline_cnt_];
    _nj_motion_int_a_func_ =
        _nj_cnk_motion_int_a_func_table_[_nj_mot_spline_cnt_];
    _nj_cnk_draw_model_ = DRAW_MODEL;
    njGetkmPointer();
    draw_shape_tree(object);
    njSetkmPointer();
}

void njCnkSimpleDrawMotionOld(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                              Float frame)
{
    START_MOTION(motion, frame)
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ =
        _nj_cnk_motion_int_f_func_table_[_nj_mot_spline_cnt_];
    _nj_motion_int_a_func_ =
        _nj_cnk_motion_int_a_func_table_old_[_nj_mot_spline_cnt_];
    njGetkmPointer();
    draw_motion_tree(object);
    njSetkmPointer();
}

void njCnkSimpleDrawShapeMotionOld(NJS_CNK_OBJECT *object, NJS_MOTION *motion,
                                   NJS_MOTION *shape, Float frame)
{
    START_MOTION(motion, frame)
    START_SHAPE(shape, frame)
    _nj_cnk_shape_ = _nj_cnk_s_shape_int_func_table_[_nj_mot_shape_spline_cnt_];
    SELECT_STEPS(object)
    _nj_motion_int_f_func_ =
        _nj_cnk_motion_int_f_func_table_[_nj_mot_spline_cnt_];
    _nj_motion_int_a_func_ =
        _nj_cnk_motion_int_a_func_table_old_[_nj_mot_spline_cnt_];
    _nj_cnk_draw_model_ = DRAW_MODEL;
    njGetkmPointer();
    draw_shape_tree(object);
    njSetkmPointer();
}
