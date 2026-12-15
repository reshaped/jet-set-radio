#include "runtime.h"
#include "draw/render.h"
#include "motion/angles.h"
#include "hud/hud_meters.h"
#include "menu/game_menu.h"
#include "system/member_offset.h"

#ifdef NONMATCHING
#include "wide.h"
#endif

/* BAR_HEALTH points of health take BAR_WIDTH pixels of bar */
#define BAR_HEALTH 150.0F
#define BAR_WIDTH 240.0F
#define BAR_BACK_COLOR 0xff25273b
#define BAR_LOW_COLOR 0xffff0000
#define BAR_FILL_COLOR 0xffffaa00

static inline void set_meter_vertex(PolygonVertex *vertex, Vec3 *point, float x,
                                    float y, unsigned color)
{
    float screen_x = point->x + x;
#ifdef NONMATCHING
    /* the port squeezes x about wide_anchor for a 16:9 picture */
    vertex->x = port_screen_x(screen_x);
#else
    vertex->x = screen_x;
#endif
    vertex->y = point->y + y;
    vertex->z = -1.0F / point->z;
    vertex->col = color;
}

void draw_health_meter(HealthMeter *meter, float x, float y)
{
    PolygonVertex vertices[4];
    float fill = (meter->displayed / BAR_HEALTH) * BAR_WIDTH;
    float width = (meter->maximum / BAR_HEALTH) * BAR_WIDTH;
    unsigned color;
    register Vec3 *front, *top;
    int low_offset;

    game_meter_back[2].x = game_meter_back[0].x + width;
    game_meter_back[3].x = game_meter_back[1].x + width;
    set_meter_vertex(&vertices[0], &game_meter_back[0], x, y, BAR_BACK_COLOR);
    set_meter_vertex(&vertices[1], &game_meter_back[1], x, y, BAR_BACK_COLOR);
    set_meter_vertex(&vertices[2], &game_meter_back[2], x, y, BAR_BACK_COLOR);
    set_meter_vertex(&vertices[3], &game_meter_back[3], x, y, BAR_BACK_COLOR);
    njDrawPolygon(vertices, 4, 0);

#ifdef __MWERKS__
    /* this asm sets top and front to game_meter_front, as the port's two
     * lines below do. it loads game_meter_front ahead of low_offset, and
     * copies it to a second register, as the original's code does */
    /* clang-format off */
    asm {
        MOV.L game_meter_front, R4
        MOV R4, front
    }
    /* clang-format on */
    low_offset = MEMBER_OFFSET(HealthMeter, low);
    /* clang-format off */
    asm {
        .set noreorder
        MOV front, R4
        MOV R4, top
        .set reorder
    }
/* clang-format on */
#else
    top = front = game_meter_front;
    low_offset = MEMBER_OFFSET(HealthMeter, low);
#endif
    top[2].x = front[0].x + fill;
    front[3].x = front[1].x + fill;
    if (*(unsigned char *)((char *)meter + low_offset)) {
        color = BAR_LOW_COLOR |
                (((int)(fabsf(njSin(meter->angle)) * 255) & 0xff) << 8);
    } else if (meter->recovering) {
        color =
            BAR_FILL_COLOR | ((int)(fabsf(njSin(meter->angle)) * 255) & 0xff);
    } else {
        color = BAR_FILL_COLOR;
    }

    set_meter_vertex(&vertices[0], &game_meter_front[0], x, y, color);
    set_meter_vertex(&vertices[1], &game_meter_front[1], x, y, color);
    set_meter_vertex(&vertices[2], &game_meter_front[2], x, y, color);
    set_meter_vertex(&vertices[3], &game_meter_front[3], x, y, color);
    njDrawPolygon(vertices, 4, 0);
}
