#include "draw/chunk_light.h"
#include "stages/lights.h"

Vec3 *get_stage_light_direction(void)
{
    return &stage_light_direction;
}

void get_stage_light_color(float *red, float *green, float *blue)
{
    *red = cell_red;
    *green = cell_green;
    *blue = cell_blue;
}
