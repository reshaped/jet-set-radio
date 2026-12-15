#include "motion/vector.h"
#include "stages/lights.h"

CellLight *cell_lights;
CellColorLight *cell_colors;
int cell_colors_enabled, cell_light_enabled;
Vec3 camera_light_direction;
float color_ticks, light_ticks;

Vec3 step_color_direction;
float step_secondary_b, step_secondary_g, step_secondary_r;
float step_primary_b, step_primary_g, step_primary_r;
Vec3 stage_light_direction;
float secondary_b, secondary_g, secondary_r;
float primary_b, primary_g, primary_r;
unsigned *secondary_out, *primary_out;
Vec3 *direction_out;

Vec3 step_cell_direction;
float step_ambient, step_intensity, step_blue, step_green, step_red;
Vec3 cell_direction;
float cell_ambient, cell_intensity, cell_blue, cell_green, cell_red;

#define SET_CELL_LIGHT()                                                       \
    do {                                                                       \
        cell_red = r;                                                          \
        cell_green = g;                                                        \
        cell_blue = b;                                                         \
        cell_intensity = intensity;                                            \
        cell_ambient = ambient;                                                \
        cell_direction.x = x;                                                  \
        cell_direction.y = y;                                                  \
        cell_direction.z = z;                                                  \
        camera_light_direction.x = x;                                          \
        camera_light_direction.y = y;                                          \
        camera_light_direction.z = z;                                          \
        njUnitVector(&camera_light_direction);                                 \
    } while (0)

void init_cell_light(CellLight *lights, float r, float g, float b, float x,
                     float y, float z, float intensity, float ambient)
{
    cell_light_enabled = 1;
    SET_CELL_LIGHT();
    cell_lights = lights;
    light_ticks = 0;
}

void disable_cell_light(void)
{
    cell_light_enabled = 0;
}

void set_cell_light(float r, float g, float b, float x, float y, float z,
                    float intensity, float ambient)
{
    SET_CELL_LIGHT();
}

void fade_cell_light(float r, float g, float b, float x, float y, float z,
                     float intensity, float ambient, float ticks)
{
    light_ticks = ticks;
    step_red = (r - cell_red) / ticks;
    step_green = (g - cell_green) / ticks;
    step_blue = (b - cell_blue) / ticks;
    step_intensity = (intensity - cell_intensity) / ticks;
    step_ambient = (ambient - cell_ambient) / ticks;
    step_cell_direction.x = (x - cell_direction.x) / ticks;
    step_cell_direction.y = (y - cell_direction.y) / ticks;
    step_cell_direction.z = (z - cell_direction.z) / ticks;
}

void select_cell_light(int cell)
{
    if (cell_lights) {
        set_cell_light(cell_lights[cell].red, cell_lights[cell].green,
                       cell_lights[cell].blue, cell_lights[cell].direction.x,
                       cell_lights[cell].direction.y,
                       cell_lights[cell].direction.z,
                       cell_lights[cell].intensity, cell_lights[cell].ambient);
    }
}
