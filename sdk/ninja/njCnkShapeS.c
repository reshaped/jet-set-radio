/* the simple chunk draw's shape setup and its two shape steps. SIMPLE_SHAPE
 * adds NJD_CV_VN_D8, the vertex list with both normals and colors. the spline
 * step splines the points only: its normals blend linearly */
#define SIMPLE_SHAPE
#define INIT_SHAPE njCnkInitSimpleShapeData
#include "ninja/njcnkshapeinit.h"

void njCnkSimpleShapeLinearPoint(NJS_CNK_OBJECT *object);
void njCnkSimpleShapeSplinePoint(NJS_CNK_OBJECT *object);

/* indexed by _nj_mot_shape_spline_cnt_: 0 for a linear shape motion, 1 for any
 * other */
CnkNodeStep _nj_cnk_s_shape_int_func_table_[2] = {njCnkSimpleShapeLinearPoint,
                                                  njCnkSimpleShapeSplinePoint};

#define SPLINE_SHAPE
#define DRAW_SHAPE njCnkSimpleShapeSplinePoint
#include "ninja/njcnkshapedraw.h"
#undef SPLINE_SHAPE
#undef DRAW_SHAPE

#define DRAW_SHAPE njCnkSimpleShapeLinearPoint
#include "ninja/njcnkshapedraw.h"
