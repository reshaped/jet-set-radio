#include <assert.h>
#include "stages/lights.h"

CellLight *cell_lights;
static int calls;

void fade_cell_light(float r, float g, float b, float x, float y, float z,
                     float intensity, float ambient, float frames)
{
    assert(r == 1 && g == 2 && b == 3);
    assert(x == -4 && y == 5 && z == -6);
    assert(intensity == 7 && ambient == 8);
    assert(frames == (calls ? 0x1p31F : 30.0F));
    ++calls;
}

int main(void)
{
    CellLight lights[2] = {{0}, {1, 2, 3, {-4, 5, -6}, 7, 8}};
    fade_to_cell_light(1, 30);
    assert(!calls);
    cell_lights = lights;
    fade_to_cell_light(1, 30);
    /* 0x80000000 ticks must reach fade_cell_light as 2^31, not -2^31 */
    fade_to_cell_light(1, 0x80000000U);
    assert(calls == 2);
    return 0;
}
