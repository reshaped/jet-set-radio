#include "stages/lights.h"
#include "task/stack.h"

#ifdef __MWERKS__
/* fade_cell_light's register arguments. the caller pushes the ninth,
 * duration, which does not fit in FR4 to FR11 */
typedef void (*LightCall)(float, float, float, float, float, float, float,
                          float);

static inline LightCall light_call(void)
{
    register LightCall fn;
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L fade_cell_light, R0
        MOV R0, fn
        .set reorder
    }
    /* clang-format on */
    return fn;
}

static inline void push_duration(register float duration)
{
    /* clang-format off */
    asm {
        .set noreorder
        FMOV.S duration, @-R15
        .set reorder
    }
    /* clang-format on */
}

#define LIGHT_FIELD(field) ((float *)((char *)&lights->field + offset))
#endif

void fade_to_cell_light(int cell, unsigned ticks)
{
    CellLight *lights = cell_lights;
    if (lights) {
#ifdef __MWERKS__
        unsigned offset = cell * sizeof(CellLight);
        float duration = ticks;
        LightCall fn = light_call();
        float *ambient = LIGHT_FIELD(ambient);
        float *intensity = LIGHT_FIELD(intensity);
        float *z = LIGHT_FIELD(direction.z);
        float *y = LIGHT_FIELD(direction.y);
        float *x = LIGHT_FIELD(direction.x);
        float *b = LIGHT_FIELD(blue);
        float *g = LIGHT_FIELD(green);
        float *r = LIGHT_FIELD(red);

        push_duration(duration);
        fn(*r, *g, *b, *x, *y, *z, *intensity, *ambient);
        pop_argument();
#else
        fade_cell_light(lights[cell].red, lights[cell].green, lights[cell].blue,
                        lights[cell].direction.x, lights[cell].direction.y,
                        lights[cell].direction.z, lights[cell].intensity,
                        lights[cell].ambient, ticks);
#endif
    }
}
