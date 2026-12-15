/* object lights and their directions. nothing reads object_lights or
 * object_light_directions */
#include "motion/vec3.h"

typedef struct {
    float red, green, blue;
} LightColor;

typedef struct {
    LightColor color;
    unsigned primary, secondary;
    float intensity, ambient;
} ObjectLight;

typedef struct {
    Vec3 direction;
    unsigned primary, secondary;
} ObjectLightDirection;

static ObjectLight object_lights_sets[32] = {
#include "content/object_lights_sets.inc"
};

ObjectLight *object_lights[39] = {
    &object_lights_sets[0],  &object_lights_sets[1],  &object_lights_sets[2],
    &object_lights_sets[3],  &object_lights_sets[4],  &object_lights_sets[5],
    &object_lights_sets[6],  &object_lights_sets[7],  &object_lights_sets[8],
    &object_lights_sets[9],  &object_lights_sets[10], &object_lights_sets[11],
    &object_lights_sets[12], &object_lights_sets[13], &object_lights_sets[14],
    &object_lights_sets[15], &object_lights_sets[16], &object_lights_sets[17],
    &object_lights_sets[18], &object_lights_sets[19], &object_lights_sets[20],
    &object_lights_sets[21], &object_lights_sets[22], &object_lights_sets[23],
    &object_lights_sets[24], &object_lights_sets[25], &object_lights_sets[26],
    &object_lights_sets[27], &object_lights_sets[28], &object_lights_sets[29],
    &object_lights_sets[30], &object_lights_sets[31], &object_lights_sets[31],
    &object_lights_sets[31], &object_lights_sets[31], &object_lights_sets[31],
    &object_lights_sets[31], &object_lights_sets[31], 0,
};

static ObjectLightDirection object_light_directions_sets[32] = {
#include "content/object_light_directions_sets.inc"
};

ObjectLightDirection *object_light_directions[39] = {
    &object_light_directions_sets[0],
    &object_light_directions_sets[1],
    &object_light_directions_sets[2],
    &object_light_directions_sets[3],
    &object_light_directions_sets[4],
    &object_light_directions_sets[5],
    &object_light_directions_sets[6],
    &object_light_directions_sets[7],
    &object_light_directions_sets[8],
    &object_light_directions_sets[9],
    &object_light_directions_sets[10],
    &object_light_directions_sets[11],
    &object_light_directions_sets[12],
    &object_light_directions_sets[13],
    &object_light_directions_sets[14],
    &object_light_directions_sets[15],
    &object_light_directions_sets[16],
    &object_light_directions_sets[17],
    &object_light_directions_sets[18],
    &object_light_directions_sets[19],
    &object_light_directions_sets[20],
    &object_light_directions_sets[21],
    &object_light_directions_sets[22],
    &object_light_directions_sets[23],
    &object_light_directions_sets[24],
    &object_light_directions_sets[25],
    &object_light_directions_sets[26],
    &object_light_directions_sets[27],
    &object_light_directions_sets[28],
    &object_light_directions_sets[29],
    &object_light_directions_sets[30],
    &object_light_directions_sets[31],
    &object_light_directions_sets[31],
    &object_light_directions_sets[31],
    &object_light_directions_sets[31],
    &object_light_directions_sets[31],
    &object_light_directions_sets[31],
    &object_light_directions_sets[31],
    0,
};
