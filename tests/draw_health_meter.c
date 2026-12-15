#include <assert.h>
#include <string.h>
#include "menu/game_menu.h"
#include "draw/render.h"
#include "hud/hud_meters.h"

void draw_health_meter(HealthMeter *meter, float x, float y);

Vec3 game_meter_back[4] = {
    {34, 36, -1}, {20, 50, -2}, {0, 37, -4}, {0, 51, -8}};
Vec3 game_meter_front[4] = {
    {33, 35, -8}, {19, 49, -4}, {0, 36, -2}, {0, 50, -1}};

static PolygonVertex polygons[2][4];
static int draws, sine_calls;

float njSin(int angle)
{
    ++sine_calls;
    assert(angle == 0x3000);
    return -0.5F;
}

void njDrawPolygon(PolygonVertex *vertices, int count, int flags)
{
    assert(draws < 2 && count == 4 && flags == 0);
    memcpy(polygons[draws++], vertices, sizeof(polygons[0]));
}

static void check_meter(HealthMeter *meter, float width, float fill,
                        unsigned color)
{
    static const Vec3 corners[2][4] = {
        {{34, 36, 1}, {20, 50, 0.5F}, {34, 37, 0.25F}, {20, 51, 0.125F}},
        {{33, 35, 0.125F}, {19, 49, 0.25F}, {33, 36, 0.5F}, {19, 50, 1}}};
    int layer, i;

    draws = sine_calls = 0;
    draw_health_meter(meter, 8, -3);
    assert(draws == 2);
    assert(sine_calls == (meter->low || meter->recovering));
    for (layer = 0; layer < 2; ++layer) {
        for (i = 0; i < 4; ++i) {
            const Vec3 *corner = &corners[layer][i];
            const PolygonVertex *v = &polygons[layer][i];
            float span = layer ? fill : width;
            assert(v->x == corner->x + 8 + (i >= 2 ? span : 0));
            assert(v->y == corner->y - 3);
            assert(v->z == corner->z);
            assert(v->col == (layer ? color : 0xff25273b));
        }
    }
    assert(game_meter_back[2].x == 34 + width &&
           game_meter_back[3].x == 20 + width);
    assert(game_meter_front[2].x == 33 + fill &&
           game_meter_front[3].x == 19 + fill);
}

int main(void)
{
    HealthMeter meter = {.maximum = 150, .displayed = 75, .angle = 0x3000};

    check_meter(&meter, 240, 120, 0xffffaa00);
    meter.recovering = 1;
    meter.displayed = 0;
    check_meter(&meter, 240, 0, 0xffffaa7f);
    /* the low pulse wins while the meter is also recovering */
    meter.low = 1;
    meter.maximum = meter.displayed = 75;
    check_meter(&meter, 120, 120, 0xffff7f00);
    meter.recovering = 0;
    check_meter(&meter, 120, 120, 0xffff7f00);
    return 0;
}
