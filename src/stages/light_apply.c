#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "stages/lights.h"

void step_cell_lighting(void)
{
    if (cell_light_enabled) {
        --light_ticks;
        if (light_ticks < 0) {
            light_ticks = 0;
            step_red = 0;
            step_green = 0;
            step_blue = 0;
            step_intensity = 0;
            step_ambient = 0;
            step_cell_direction.x = 0;
            step_cell_direction.y = 0;
            step_cell_direction.z = 0;
        }
        cell_red += step_red;
        cell_green += step_green;
        cell_blue += step_blue;
        cell_intensity += step_intensity;
        cell_ambient += step_ambient;
        cell_direction.x += step_cell_direction.x;
        cell_direction.y += step_cell_direction.y;
        cell_direction.z += step_cell_direction.z;
        njCalcVector(0, &cell_direction, &camera_light_direction);
        njUnitVector(&camera_light_direction);
    }
    if (cell_colors_enabled) {
        --color_ticks;
        if (color_ticks < 0) {
            color_ticks = 0;
            step_primary_r = 0;
            step_primary_g = 0;
            step_primary_b = 0;
            step_secondary_r = 0;
            step_secondary_g = 0;
            step_secondary_b = 0;
            step_color_direction.x = 0;
            step_color_direction.y = 0;
            step_color_direction.z = 0;
        }
        primary_r += step_primary_r;
        primary_g += step_primary_g;
        primary_b += step_primary_b;
        secondary_r += step_secondary_r;
        secondary_g += step_secondary_g;
        secondary_b += step_secondary_b;
        stage_light_direction.x += step_color_direction.x;
        stage_light_direction.y += step_color_direction.y;
        stage_light_direction.z += step_color_direction.z;
    }
}

void apply_cell_light(void);
void apply_cell_colors(void);

void apply_cell_lighting(void)
{
    apply_cell_light();
    apply_cell_colors();
}

void apply_cell_light(void)
{
    if (cell_light_enabled) {
        njCnkSetEasyLight(camera_light_direction.x, camera_light_direction.y,
                          camera_light_direction.z);
        njCnkSetEasyLightColor(cell_red, cell_green, cell_blue);
        njCnkSetEasyLightIntensity(cell_intensity, cell_ambient);
        njCnkSetSimpleLight(camera_light_direction.x, camera_light_direction.y,
                            camera_light_direction.z);
        njCnkSetSimpleLightColor(cell_red, cell_green, cell_blue);
        njCnkSetSimpleLightIntensity(cell_intensity, cell_ambient);
    }
}

#define COLOR(r, g, b)                                                         \
    (0xff000000U | ((unsigned char)(r) << 16) | ((unsigned char)(g) << 8) |    \
     (unsigned char)(b))

void apply_cell_colors(void)
{
    int r = primary_r, g = primary_g, b = primary_b;
    int r2 = secondary_r, g2 = secondary_g, b2 = secondary_b;

    if (cell_colors_enabled) {
        if (direction_out) {
            direction_out->x = stage_light_direction.x;
            direction_out->y = stage_light_direction.y;
            direction_out->z = stage_light_direction.z;
        }
        if (primary_out) {
            *primary_out = COLOR(r, g, b);
        }
        if (secondary_out) {
            *secondary_out = COLOR(r2, g2, b2);
        }
    }
}
