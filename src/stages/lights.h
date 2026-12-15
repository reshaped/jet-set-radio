#ifndef JGR_STAGE_LIGHTS_H
#define JGR_STAGE_LIGHTS_H

#include "stages/resources.h"

/* apply_cell_light gives the cell light to both of Ninja's chunk lights,
 * through njCnkSetEasyLight and njCnkSetSimpleLight. cell_lights and
 * cell_colors hold each cell's values, or are null. step_cell_lighting
 * steps only the enabled fades */
extern CellLight *cell_lights;
extern CellColorLight *cell_colors;
extern int cell_colors_enabled, cell_light_enabled;

/* the unit vector apply_cell_light passes to Ninja. init_cell_light and
 * set_cell_light set it to the x, y and z they take, normalized.
 * step_cell_lighting sets it to cell_direction turned by the current
 * matrix, normalized */
extern Vec3 camera_light_direction;
/* the steps left in each fade, which step_cell_lighting counts down */
extern float color_ticks, light_ticks;

/* what each step of the color fade adds */
extern Vec3 step_color_direction;
extern float step_secondary_b, step_secondary_g, step_secondary_r;
extern float step_primary_b, step_primary_g, step_primary_r;

/* the cell colors and their direction. the channels run from 0 to 255 */
extern Vec3 stage_light_direction;
extern float secondary_b, secondary_g, secondary_r;
extern float primary_b, primary_g, primary_r;
/* the outputs init_cell_colors takes, which apply_cell_colors writes */
extern unsigned *secondary_out, *primary_out;
extern Vec3 *direction_out;

/* what each step of the light fade adds */
extern Vec3 step_cell_direction;
extern float step_ambient, step_intensity, step_blue, step_green, step_red;

/* the cell light, with color channels from 0 to 1. cell_direction is in
 * world space */
extern Vec3 cell_direction;
extern float cell_ambient, cell_intensity, cell_blue, cell_green, cell_red;

/* set the cell light with no fade of its own. a fade in progress keeps
 * adding its steps to the new values */
void set_cell_light(float r, float g, float b, float x, float y, float z,
                    float intensity, float ambient);
/* fade the cell light to these values in ticks steps. it lands on them
 * only when ticks is a positive whole number */
void fade_cell_light(float r, float g, float b, float x, float y, float z,
                     float intensity, float ambient, float ticks);

/* while the cell colors are enabled, write them to each output that isn't
 * null. each color goes out packed as opaque ARGB8888 */
void apply_cell_colors(void);
/* fade_to_cell_light fades the cell light to cell's entry in cell_lights.
 * fade_to_cell_colors fades the cell colors to cell's entry in cell_colors.
 * each does nothing while its table is null */
void fade_to_cell_light(int cell, unsigned ticks);
void fade_to_cell_colors(int cell, int ticks);
/* set and fade the cell colors as set_cell_light and fade_cell_light do
 * the cell light */
void set_cell_colors(unsigned char r, unsigned char g, unsigned char b,
                     unsigned char r2, unsigned char g2, unsigned char b2,
                     float x, float y, float z);
void fade_cell_colors(unsigned char r, unsigned char g, unsigned char b,
                      unsigned char r2, unsigned char g2, unsigned char b2,
                      float x, float y, float z, float ticks);

#endif
