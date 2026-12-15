#ifndef JGR_DRAW_MATRIX_H
#define JGR_DRAW_MATRIX_H

#include "motion/vec3.h"

/* Ninja's matrix calls, declared once for each build. a null matrix is the
 * current one, and an angle is in 1/65536 turns */
#ifdef NONMATCHING
#include <sg_xpt.h>
#include <njtypes.h>
#undef UV

/* the port's arm takes Ninja's NJS_MATRIX, to which MATRIX_ARG casts a matrix
 * the game saves */
typedef NJS_MATRIX NinjaMatrix;
#define MATRIX_ARG(m) ((NJS_MATRIX *)(m))

void njUnitMatrix(NJS_MATRIX *matrix);
void njGetMatrix(NJS_MATRIX *matrix);
void njSetMatrix(NJS_MATRIX *dest, NJS_MATRIX *src);
void njMultiMatrix(NJS_MATRIX *dest, NJS_MATRIX *src);
void njRotateZ(NJS_MATRIX *matrix, Angle angle);

int njPushMatrix(NJS_MATRIX *matrix);
int njPopMatrix(Uint32 count);
int njPushMatrixEx(void);
int njPopMatrixEx(void);
void njScale(NJS_MATRIX *matrix, float x, float y, float z);
void njTranslate(NJS_MATRIX *matrix, float x, float y, float z);
void njRotateX(NJS_MATRIX *matrix, Angle angle);
void njRotateY(NJS_MATRIX *matrix, Angle angle);
void njRotateXYZ(NJS_MATRIX *matrix, Angle x, Angle y, Angle z);
void njRotateZXY(NJS_MATRIX *matrix, Angle x, Angle y, Angle z);
void njUnitRotPortion(NJS_MATRIX *matrix);
void njUnitTransPortion(NJS_MATRIX *matrix);
#ifdef DREAMCAST
#include <ninja_zam.h>
#endif
#else
/* the original's arm takes the game's own types. a matrix the game saves is
 * float[4][4], and NinjaMatrix is 16 floats */
#define MATRIX_ARG(m) (m)

void njUnitMatrix(float matrix[4][4]);
void njGetMatrix(float matrix[4][4]);
void njSetMatrix(float dest[4][4], float src[4][4]);
void njMultiMatrix(float dest[4][4], float src[4][4]);
void njRotateZ(float matrix[4][4], int angle);

typedef float NinjaMatrix[16];
int njPushMatrix(NinjaMatrix *matrix);
int njPopMatrix(unsigned count);
int njPushMatrixEx(void);
int njPopMatrixEx(void);
void njScale(NinjaMatrix *matrix, float x, float y, float z);
void njTranslate(NinjaMatrix *matrix, float x, float y, float z);
void njRotateX(NinjaMatrix *matrix, int angle);
void njRotateY(NinjaMatrix *matrix, int angle);
void njRotateXYZ(NinjaMatrix *matrix, int x, int y, int z);
void njRotateZXY(NinjaMatrix *matrix, int x, int y, int z);
void njUnitRotPortion(NinjaMatrix *matrix);
void njUnitTransPortion(NinjaMatrix *matrix);
#endif

/* the game's own calls, each on the current matrix. a point takes the
 * matrix's translation and a vector doesn't. transform_radius gives the
 * length of a radius under the matrix, taken along the diagonal (1, 1, 1).
 * transform_points and transform_vectors transform count Vec3s from src to
 * dst. count must be at least 1, since a count of 0 runs 2^32 passes */
void rotate_x(int angle);
void rotate_y(int angle);
void rotate_z(int angle);
void translate(float x, float y, float z);
void scale_matrix(float x, float y, float z);
void scale_y(float scale);
float transform_radius(float radius);
void transform_point(Vec3 *src, Vec3 *dst);
void transform_points(Vec3 *src, Vec3 *dst, unsigned count);
void transform_vectors(Vec3 *src, Vec3 *dst, unsigned count);
void transform_axes(Vec3 *axes);
void transform_vector(Vec3 *src, Vec3 *dst);

/* src under matrix as a direction, with no translation added. a null matrix
 * is the current one */
#ifdef NONMATCHING
void njCalcVector(NinjaMatrix *matrix, Vec3 *src, Vec3 *dst);
#ifdef DREAMCAST
ZAM_INLINE void zam_src_njCalcVector(NinjaMatrix *m, Vec3 *vs, Vec3 *vd)
{
    shz_vec3_t v;

    if (m != NULL) {
        (njCalcVector)(m, vs, vd);
        return;
    }
    v = shz_xmtrx_transform_vec3(shz_vec3_init(vs->x, vs->y, vs->z));
    if (_nj_matrix_flag_) {
        v = shz_vec3_normalize_safe(v);
    }
    *vd = (Vec3){v.x, v.y, v.z};
}
#define njCalcVector(m, vs, vd) zam_src_njCalcVector(m, vs, vd)
#endif
#else
void njCalcVector(void *matrix, Vec3 *src, Vec3 *dst);
#endif

#endif
