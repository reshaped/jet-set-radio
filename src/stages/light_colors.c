#include "stages/lights.h"

#define SET_CELL_COLORS()                                                      \
    do {                                                                       \
        stage_light_direction.x = x;                                           \
        stage_light_direction.y = y;                                           \
        stage_light_direction.z = z;                                           \
        primary_r = r;                                                         \
        primary_g = g;                                                         \
        primary_b = b;                                                         \
        secondary_r = r2;                                                      \
        secondary_g = g2;                                                      \
        secondary_b = b2;                                                      \
    } while (0)

void init_cell_colors(unsigned *primary, unsigned *secondary, Vec3 *direction,
                      unsigned char r, unsigned char g, unsigned char b,
                      unsigned char r2, unsigned char g2, unsigned char b2,
                      float x, float y, float z, CellColorLight *colors)
{
    cell_colors_enabled = 1;
    direction_out = direction;
    primary_out = primary;
    secondary_out = secondary;
    SET_CELL_COLORS();
    cell_colors = colors;
    color_ticks = 0;
}

void disable_cell_colors(void)
{
    cell_colors_enabled = 0;
}

void set_cell_colors(unsigned char r, unsigned char g, unsigned char b,
                     unsigned char r2, unsigned char g2, unsigned char b2,
                     float x, float y, float z)
{
    SET_CELL_COLORS();
}

void fade_cell_colors(unsigned char r, unsigned char g, unsigned char b,
                      unsigned char r2, unsigned char g2, unsigned char b2,
                      float x, float y, float z, float ticks)
{
    color_ticks = ticks;
    step_primary_r = (r - primary_r) / ticks;
    step_primary_g = (g - primary_g) / ticks;
    step_primary_b = (b - primary_b) / ticks;
    step_secondary_r = (r2 - secondary_r) / ticks;
    step_secondary_g = (g2 - secondary_g) / ticks;
    step_secondary_b = (b2 - secondary_b) / ticks;
    step_color_direction.x = (x - stage_light_direction.x) / ticks;
    step_color_direction.y = (y - stage_light_direction.y) / ticks;
    step_color_direction.z = (z - stage_light_direction.z) / ticks;
}
