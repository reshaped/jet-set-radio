#ifndef JGR_MOTION_VECTOR_H
#define JGR_MOTION_VECTOR_H

#include "motion/vec3.h"

/* the angle between a and b in 1/65536 turns, from 0 to a half turn. it is 0
 * where either is zero */
int angle_between_vectors(Vec3 *a, Vec3 *b);
void vector_cross(Vec3 *a, Vec3 *b, Vec3 *result);
/* scale v to unit length, and return its length before. the original leaves a
 * zero vector as it is */
float normalize_vector(Vec3 *v);
float vector_dot(Vec3 *a, Vec3 *b);
float vector_distance(Vec3 *a, Vec3 *b);
/* the distance between a and b in x and z, without y */
float horizontal_distance(Vec3 *a, Vec3 *b);
/* Ninja's, declared with the game's Vec3. njScalor2 is the square of the
 * length njScalor gives. a null matrix is the current one */
float njDistanceP2P(Vec3 *a, Vec3 *b);
float njUnitVector(Vec3 *vector);
float njInnerProduct(Vec3 *a, Vec3 *b);
float njScalor(Vec3 *vector);
float njScalor2(Vec3 *vector);
float njOuterProduct(Vec3 *a, Vec3 *b, Vec3 *out);
void njCalcPoint(float matrix[4][4], Vec3 *in, Vec3 *out);
void njCalcVectors(float *matrix, Vec3 *input, Vec3 *output, int count);
void njAddVector(Vec3 *dst, Vec3 *src);
void njSubVector(Vec3 *dst, Vec3 *src);

#endif
