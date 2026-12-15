#include "motion/shadow.h"
#include "task/demo.h"
#include "draw/ninja_state.h"
#include "camera/view.h"
#include "draw/chunk_light.h"

int replay_camera;
Camera current_camera;
float replay_elapsed;

void default_lights(void)
{
    Vec3 light = {1, 0, 0};

    njSetCamera(&current_camera);
    njCnkSetSimpleLightColor(1, 1, 1);
    njCnkSetSimpleLight(light.x, light.y, light.z);
    njCnkSetSimpleLightIntensity(1, 0);
    /* the original passes light.x for z here, unlike the calls around it.
     * this light points along (1, 0, 1) */
    set_chunk_light_direction(light.x, light.y, light.x);
    set_chunk_light_intensity(1, 0);
    set_chunk_light_colors(-1, -1);
    njCnkSetEasyLightColor(1, 1, 1);
    njCnkSetEasyLight(light.x, light.y, light.z);
    njCnkSetEasyLightIntensity(1, 0);
    set_light_vector(&light, SHADOW_EXTRUSION);
}
