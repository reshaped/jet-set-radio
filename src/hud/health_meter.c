#include "textures/interface.h"
#include "player/player.h"
#include "menu/game_menu.h"
#include "task/factories.h"
#include "hud/trick_display.h"
#include "hud/hud_meters.h"
#ifdef NONMATCHING
#include "wide.h"
#endif
#include "hud/meter_assets.h"

enum {
    HEALTH_METER_SETUP = 0,
    HEALTH_METER_SAMPLE = 1,
    HEALTH_METER_APPROACH = 2,
    HEALTH_METER_HOLD = 3,
    HEALTH_METER_PULSE_STEP = 0x71c
};

#define HEALTH_METER_SPRITE_Z (-0.9F)
#define HEALTH_METER_NORMAL_BACK_Z (-0.89F)
#define HEALTH_METER_NORMAL_FRONT_Z (-0.88F)
#define HEALTH_METER_BAR_ONLY_Z (-0.19F)

void init_health_meter(HealthMeter *meter);
void update_health_meter(HealthMeter *meter);
void draw_health_meter_task(HealthMeter *meter);
void destroy_health_meter(HealthMeter *meter);

#ifdef NONMATCHING
static void init_health_meter_cb(Task *task)
{
    init_health_meter((HealthMeter *)task);
}
static void update_health_meter_cb(Task *task)
{
    update_health_meter((HealthMeter *)task);
}
static void draw_health_meter_task_cb(Task *task)
{
    draw_health_meter_task((HealthMeter *)task);
}
static void destroy_health_meter_cb(Task *task)
{
    destroy_health_meter((HealthMeter *)task);
}
#endif

Task *create_health_meter(Task *parent, int mode)
{
    HealthMeter *meter = (HealthMeter *)find_task(TASK_HEALTH_METER);

    if (meter) {
        return &meter->task;
    }
#ifdef NONMATCHING
    meter = (HealthMeter *)create_task(
        parent, update_health_meter_cb, draw_health_meter_task_cb,
        init_health_meter_cb, destroy_health_meter_cb, sizeof(HealthMeter),
        TASK_HEALTH_METER, 0);
#else
    meter = (HealthMeter *)create_task(
        parent, (TaskCallback)update_health_meter,
        (TaskCallback)draw_health_meter_task, (TaskCallback)init_health_meter,
        (TaskCallback)destroy_health_meter, sizeof(HealthMeter),
        TASK_HEALTH_METER, 0);
#endif
    meter->mode = mode;
    return &meter->task;
}

void init_health_meter(HealthMeter *meter)
{
    Player *player;

    meter->state = HEALTH_METER_SETUP;
    player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        meter->maximum = meter->health = meter->previous_health =
            meter->displayed = player->max_health;
    }
    meter->low = 0;
    meter->angle = 0;
    meter->x = 0;
    meter->y = 0;
    position_sprites(game_meter_sprite, 0, 0, HEALTH_METER_SPRITE_Z);
}

void update_health_meter(HealthMeter *meter)
{
    Player *player;

    switch (meter->state) {
    case HEALTH_METER_SETUP:
        if (meter->mode == HEALTH_METER_BAR_ONLY) {
            game_meter_back[0].z = HEALTH_METER_BAR_ONLY_Z;
            game_meter_back[1].z = HEALTH_METER_BAR_ONLY_Z;
            game_meter_back[2].z = HEALTH_METER_BAR_ONLY_Z;
            game_meter_back[3].z = HEALTH_METER_BAR_ONLY_Z;
            game_meter_front[0].z = HEALTH_METER_BAR_ONLY_Z;
            game_meter_front[1].z = HEALTH_METER_BAR_ONLY_Z;
            game_meter_front[2].z = HEALTH_METER_BAR_ONLY_Z;
            game_meter_front[3].z = HEALTH_METER_BAR_ONLY_Z;
            player = (Player *)find_task(TASK_PLAYER);
            if (player) {
#ifdef NONMATCHING
                if (!meter->maximum) {
                    meter->maximum = player->max_health;
                }
#endif
                meter->health = meter->displayed = player->health;
            }
        } else {
#ifdef NONMATCHING
            /* a bar-only meter moves the shared corners to its depth, and the
             * original never moves them back. the port puts them back */
            int i;
            for (i = 0; i < 4; ++i) {
                game_meter_back[i].z = HEALTH_METER_NORMAL_BACK_Z;
                game_meter_front[i].z = HEALTH_METER_NORMAL_FRONT_Z;
            }
#endif
            meter->label = create_trick_total_task(&meter->task);
            set_trick_total_position(meter->label,
                                     game_meter_label.x + meter->x,
                                     game_meter_label.y + meter->y);
            set_trick_total_depth(meter->label, game_meter_label.z);
        }
        meter->state = HEALTH_METER_SAMPLE;
        break;
    case HEALTH_METER_SAMPLE:
        player = (Player *)find_task(TASK_PLAYER);
        if (player) {
#ifdef NONMATCHING
            if (!meter->maximum) {
                meter->maximum = meter->health = meter->previous_health =
                    meter->displayed = player->max_health;
            }
#endif
            meter->previous_health = meter->health;
            meter->health = player->health;
            if (meter->health != meter->displayed) {
                meter->state = HEALTH_METER_APPROACH;
            }
        }
        break;
    case HEALTH_METER_APPROACH:
        /* health and displayed are ints, so this tests displayed == health */
        if (meter->health + 1.0F > meter->displayed &&
            meter->health + -1.0F < meter->displayed) {
            meter->recovering = 0;
            meter->displayed = meter->health;
            meter->state = HEALTH_METER_SAMPLE;
        } else if (meter->displayed > meter->health) {
            meter->displayed -= 1.0F;
        } else if (meter->displayed < meter->health) {
            meter->displayed += 1.0F;
            meter->recovering = 1;
        }
        break;
    case HEALTH_METER_HOLD:
        break;
    }
    player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        if (meter->health < player->stats->health_step) {
            meter->low = 1;
        } else {
            meter->low = 0;
        }
    }
    if (meter->low || meter->recovering) {
#ifdef NONMATCHING
        meter->angle =
            (int)(((unsigned)meter->angle + HEALTH_METER_PULSE_STEP) &
                  (unsigned)ANGLE_MASK);
#else
        meter->angle += HEALTH_METER_PULSE_STEP;
#endif
    }
}

void draw_health_meter_task(HealthMeter *meter)
{
    if (!(stage_flags() & STAGE_NO_HEALTH)) {
#ifdef NONMATCHING
        float saved_anchor = wide_anchor;
        wide_anchor = WIDE_LEFT;
#endif
        if (meter->mode != HEALTH_METER_BAR_ONLY) {
            draw_sprites(&game_01_set_000, game_meter_sprite);
            draw_health_meter(meter, meter->x, meter->y);
        } else {
            draw_health_meter(meter, meter->x, meter->y);
        }
#ifdef NONMATCHING
        wide_anchor = saved_anchor;
#endif
    }
}

void destroy_health_meter(HealthMeter *meter)
{
    (void)meter;
}
