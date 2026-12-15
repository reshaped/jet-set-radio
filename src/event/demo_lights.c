#include "motion/shadow.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "event/demo_sequence.h"
#include "draw/chunk_light.h"

#define EASY_LIGHT_EXTRUSION 250

int demo_easy_light(DemoLights *lights)
{
    Vec3 vector;
    DemoLight *light;
    if (!lights) {
        return 0;
    }
    light = lights->primary;
    if (!light) {
        return 0;
    }
    njCalcVector(0, &light->direction, &vector);
    set_light_vector(&vector, EASY_LIGHT_EXTRUSION);
    njCnkSetEasyLight(vector.x, vector.y, vector.z);
    njCnkSetEasyLightIntensity(light->intensity, light->ambient);
    {
        int blue = light->color.channels.blue,
            green = light->color.channels.green,
            red = light->color.channels.red;
        njCnkSetEasyLightColor((unsigned char)red / 255.0F,
                               (unsigned char)green / 255.0F,
                               (unsigned char)blue / 255.0F);
    }
    return 1;
}

int demo_simple_light(DemoLights *lights)
{
    Vec3 vector;
    DemoLight *light;
    if (!lights) {
        return 0;
    }
    light = lights->primary;
    if (!light) {
        return 0;
    }
    njCalcVector(0, &light->direction, &vector);
    set_light_vector(&vector, SHADOW_EXTRUSION);
    njCnkSetSimpleLight(vector.x, vector.y, vector.z);
    njCnkSetSimpleLightIntensity(light->intensity, light->ambient);
    {
        int blue = light->color.channels.blue,
            green = light->color.channels.green,
            red = light->color.channels.red;
        njCnkSetSimpleLightColor((unsigned char)red / 255.0F,
                                 (unsigned char)green / 255.0F,
                                 (unsigned char)blue / 255.0F);
    }
    return 1;
}

int demo_secondary_light(DemoLights *lights)
{
    Vec3 vector;
    DemoLight *light;
    if (!lights) {
        return 0;
    }
    light = lights->secondary;
    if (!light) {
        return 0;
    }
    njCalcVector(0, &light->direction, &vector);
    set_chunk_light_direction(vector.x, vector.y, vector.z);
    set_chunk_light_intensity(light->intensity, light->ambient);
    set_chunk_light_colors(light->color.argb, light->secondary);
    return 1;
}

int demo_light_vector(DemoLights *lights)
{
    Vec3 vector;
    DemoLight *light;
    if (!lights) {
        return 0;
    }
    light = lights->secondary;
    if (!light) {
        return 0;
    }
    njCalcVector(0, &light->direction, &vector);
    set_light_vector(&vector, SHADOW_EXTRUSION);
    return 1;
}
