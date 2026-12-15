/* a gain of one can launches one pickup, and a gain of more launches five.
 * the first pickup to land shows the whole count. a loss shows at once. a
 * direct meter shows each change at once and launches no pickups */
#pragma opt_common_subs off
#include "hud/hud_meters.h"
#include "graffiti/graffiti.h"
#include "graffiti/graffiti_score.h"
#include "player/player.h"

/* LAUNCH_ANGLE is a pickup's launch angle in degrees on screen, where 270
 * points up. LAUNCH_SPREAD is the step between the five pickups of a larger
 * gain */
enum { LAUNCH_ANGLE = 270, LAUNCH_SPREAD = 20 };

#ifdef NONMATCHING
static void update_graffiti_meter_cb(Task *task)
{
    update_graffiti_meter((GraffitiMeter *)task);
}

static void draw_graffiti_meter_cb(Task *task)
{
    draw_graffiti_meter((GraffitiMeter *)task);
}

static void init_graffiti_meter_cb(Task *task)
{
    init_graffiti_meter((GraffitiMeter *)task);
}
#endif

Task *create_graffiti_meter(Task *parent, int mode)
{
#ifdef NONMATCHING
    GraffitiMeter *meter = (GraffitiMeter *)create_task(
        parent, update_graffiti_meter_cb, draw_graffiti_meter_cb,
        init_graffiti_meter_cb, destroy_graffiti_meter, sizeof(GraffitiMeter),
        TASK_GRAFFITI_METER, 0);
#else
    GraffitiMeter *meter = (GraffitiMeter *)create_task(
        parent, (TaskCallback)update_graffiti_meter,
        (TaskCallback)draw_graffiti_meter, (TaskCallback)init_graffiti_meter,
        destroy_graffiti_meter, sizeof(GraffitiMeter), TASK_GRAFFITI_METER, 0);
#endif
    meter->mode = mode;
    return &meter->task;
}

void sync_spray_count(void)
{
    GraffitiMeter *meter = (GraffitiMeter *)find_task(TASK_GRAFFITI_METER);
#ifdef NONMATCHING
    if (!meter) {
        return;
    }
#endif
    meter->displayed = meter->count;
}

void init_graffiti_meter(GraffitiMeter *meter)
{
    meter->state = SPRAY_METER_SETUP;
    meter->count = 0;
    meter->previous = 0;
    meter->displayed = 0;
    meter->full = 0;
    meter->count_color = SPRAY_COUNT_FULL_COLOR;
    meter->notice_visible = 1;
}

void update_graffiti_meter(GraffitiMeter *meter)
{
    Player *player;
    int level;
    switch (meter->state) {
    case SPRAY_METER_SETUP:
        switch (meter->mode) {
        case SPRAY_METER_DIRECT:
            meter->position.x = gauge_direct_position.x;
            meter->position.y = gauge_direct_position.y;
            meter->position.z = gauge_direct_position.z;
            break;
        default:
            meter->position.x = gauge_position.x;
            meter->position.y = gauge_position.y;
            meter->position.z = gauge_position.z;
            break;
        }
        meter->state = SPRAY_METER_ACTIVE;
        break;
    case SPRAY_METER_ACTIVE:
        break;
    case SPRAY_METER_HOLD:
        break;
    }

    player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        if (player->spray_capacity <= player->spray_count) {
            player->spray_count = player->spray_capacity;
        }
        if (meter->displayed >= player->spray_capacity) {
            meter->full = 1;
        } else {
            meter->full = 0;
        }
        meter->count = player->spray_count;
        if (meter->mode == SPRAY_METER_DIRECT) {
            meter->previous = meter->count;
            sync_spray_count();
        }
        /* the count's color runs from white at no cans to red at capacity */
#ifdef NONMATCHING
        if (player->spray_capacity > 0) {
            level = (meter->displayed << 8) - meter->displayed;
            level /= player->spray_capacity;
            meter->count_color = 0xffffffff - level - (level << 8);
        }
#else
        level = (meter->displayed << 8) - meter->displayed;
        level /= player->spray_capacity;
        meter->count_color = 0xffffffff - level - (level << 8);
#endif
    }
    if (meter->count > meter->previous) {
        if (meter->count - meter->previous > 1) {
            create_spray_pickup(&meter->task, LAUNCH_ANGLE);
            create_spray_pickup(&meter->task, LAUNCH_ANGLE + LAUNCH_SPREAD);
            create_spray_pickup(&meter->task, LAUNCH_ANGLE + 2 * LAUNCH_SPREAD);
            create_spray_pickup(&meter->task, LAUNCH_ANGLE + 3 * LAUNCH_SPREAD);
            create_spray_pickup(&meter->task, LAUNCH_ANGLE + 4 * LAUNCH_SPREAD);
        } else {
            create_spray_pickup(&meter->task, LAUNCH_ANGLE);
        }
    } else if (meter->count < meter->previous) {
        meter->displayed = meter->count;
    }
    meter->previous = meter->count;
}
