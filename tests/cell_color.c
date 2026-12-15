#include <assert.h>
#include "stages/lights.h"

/* only the cell light calls these, and this test leaves cell_light_enabled
 * off */
float njUnitVector(Vec3 *v)
{
    assert(0);
    return 0;
}
void njCalcVector(void *m, Vec3 *in, Vec3 *out)
{
    assert(0);
}
void njCnkSetEasyLight(float x, float y, float z)
{
    assert(0);
}
void njCnkSetEasyLightColor(float r, float g, float b)
{
    assert(0);
}
void njCnkSetEasyLightIntensity(float i, float a)
{
    assert(0);
}
void njCnkSetSimpleLight(float x, float y, float z)
{
    assert(0);
}
void njCnkSetSimpleLightColor(float r, float g, float b)
{
    assert(0);
}
void njCnkSetSimpleLightIntensity(float i, float a)
{
    assert(0);
}

static unsigned packed(CellColor rgb)
{
    return 0xff000000U | ((rgb.red & 255U) << 16) | ((rgb.green & 255U) << 8) |
           (rgb.blue & 255U);
}

int main(void)
{
    unsigned primary, secondary;
    Vec3 direction;
    CellColorLight colors[] = {
        {{0x1ff, 0x20a, 0x314}, {0x480, 0x53c, 0x664}, {1, -1, 0}},
        {{1, 50, 40}, {200, 48, 0}, {-1, 0, 1}}};
    int i;
    init_cell_colors(&primary, &secondary, &direction, 1, 2, 3, 4, 5, 6, 7, 8,
                     9, 0);
    select_cell_colors(0);
    fade_to_cell_colors(1, 30);
    apply_cell_colors();
    assert(primary == 0xff010203 && secondary == 0xff040506);
    assert(direction.x == 7 && direction.y == 8 && direction.z == 9);
    assert(color_ticks == 0);

#ifdef GAME_LIGHTS
    cell_colors = stage2_color_lights;
#else
    CellColorLight samples[STAGE2_CELL_COUNT];
    for (i = 0; i < STAGE2_CELL_COUNT; ++i) {
        /* each cell's values follow its index, so a wrong stride reads
         * another cell's */
        samples[i] = (CellColorLight){{i, 2 * i, 255 - i},
                                      {100 + i, i + 1, 240 - 2 * i},
                                      {i / 128.0F, -1, -i / 128.0F}};
    }
    cell_colors = samples;
#endif
    for (i = 0; i < STAGE2_CELL_COUNT; ++i) {
        CellColorLight *entry = &cell_colors[i];
        select_cell_colors(i);
        apply_cell_colors();
        assert(primary == packed(entry->primary) &&
               secondary == packed(entry->secondary));
        assert(direction.x == entry->direction.x &&
               direction.y == entry->direction.y);
        assert(direction.z == entry->direction.z);
    }

    assert(packed(colors[0].primary) == 0xffff0a14U);
    cell_colors = colors;
    select_cell_colors(0);
    fade_to_cell_colors(1, 2);
    apply_cell_colors();
    assert(primary == 0xffff0a14 && secondary == 0xff803c64 &&
           color_ticks == 2);
    step_cell_lighting();
    apply_cell_colors();
    assert(primary == 0xff801e1e && secondary == 0xffa43632 &&
           color_ticks == 1);
    assert(direction.x == 0 && direction.y == -0.5F && direction.z == 0.5F);
    for (i = 0; i < 2; ++i) {
        step_cell_lighting();
        apply_cell_colors();
        assert(primary == 0xff013228 && secondary == 0xffc83000 &&
               color_ticks == 0);
        assert(direction.x == -1 && direction.y == 0 && direction.z == 1);
    }

    /* select_cell_colors leaves the running fade alone. it passes each
     * channel on as its low byte */
    fade_to_cell_colors(0, 7);
    select_cell_colors(0);
    apply_cell_colors();
    assert(primary == 0xffff0a14 && secondary == 0xff803c64);
    assert(direction.x == 1 && direction.y == -1 && direction.z == 0);
    assert(color_ticks == 7);

    /* fade_to_cell_colors takes its tick count as unsigned, so -1 is
     * 2^32 - 1 ticks, which a float rounds to 2^32 */
    fade_to_cell_colors(0, -1);
    assert(color_ticks == 0x1p32F);
    return 0;
}
