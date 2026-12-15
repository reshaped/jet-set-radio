#include "stages/resources.h"
#include "motion/shadow.h"
#include "draw/matrix.h"
#include "motion/vector.h"
#include "camera/camera.h"
#include "draw/chunk_light.h"

/* light_source in view space. a unit vector once update_light_direction has
 * run */
Vec3 light_direction = {1, 1, 1};

void update_light_direction(void)
{
    Vec3 input, result;
    input.x = light_source.x;
    input.y = light_source.y;
    input.z = light_source.z;
    transform_vector(&input, &result);
    njUnitVector(&result);
    set_light_vector(&result, SHADOW_EXTRUSION);
    light_direction = result;
}

void get_light_direction(Vec3 *out)
{
    out->x = light_direction.x;
    out->y = light_direction.y;
    out->z = light_direction.z;
}

void apply_camera_lighting(void)
{
    select_cell_colors(get_stage_cell());
    set_chunk_light_direction(light_direction.x, light_direction.y,
                              light_direction.z);
    set_chunk_light_intensity(light_intensity, light_ambient);
    set_chunk_light_colors(light_color, light_dark_color);
}

void select_camera_cell_light(void)
{
    select_cell_light(get_stage_cell());
}
