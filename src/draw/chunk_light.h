#ifndef JGR_DRAW_CHUNK_LIGHT_H
#define JGR_DRAW_CHUNK_LIGHT_H

#include "draw/matrix.h"

/* the scene's light. the direction is in world space. set_chunk_light_intensity
 * is given light_intensity and light_ambient. set_chunk_light_colors is given
 * light_color and light_dark_color, packed ARGB. a stage's color fade writes
 * the direction and both colors */
extern Vec3 light_source;
extern float light_intensity, light_ambient;
extern unsigned light_color, light_dark_color;

/* the direction the stage's color fade has reached. the pointer is to the
 * fade's own vector, so a write through it moves the fade */
Vec3 *get_stage_light_direction(void);
/* the red, green and blue of the stage's cell light */
void get_stage_light_color(float *red, float *green, float *blue);

/* the light the chunk models draw under. the direction is in camera space.
 * setting it also copies Ninja's screen center and its projection distance
 * times each aspect ratio. the chunk vertices project with those copies.
 * set_chunk_light_colors takes two packed ARGB colors: lit_argb for a lit
 * vertex and dark_argb for a dark one */
void set_chunk_light_direction(float x, float y, float z);
void set_chunk_light_intensity(float intensity, float ambient);
void set_chunk_light_colors(unsigned lit_argb, unsigned dark_argb);
void draw_toon_object(void *object);

#endif
