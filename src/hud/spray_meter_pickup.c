#include "motion/angles.h"
#include "draw/screen.h"
#include "graffiti/graffiti.h"
#include "draw/chunk_light.h"
#include "draw/matrix.h"
#include "effect/effect_motion.h"
#include "menu/menu_render.h"
#include "player/player_assets.h"
#include "draw/sprite_quad.h"
#include "hud/hud_meters.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif
#include "hud/meter_assets.h"

/* motion.position holds the can's screen pixel in x and y, and its depth in
 * z. launch_angle aims the launch on screen: 0 points right,
 * and ANGLE_QUARTER_TURN points down */
typedef struct {
    Task task;
    int state, reserved;
    EffectMotion motion;
    Vec3 target;
    int model_angle_x, launch_angle;
} SprayPickup;

enum {
    TASK_SPRAY_PICKUP_FIRST = 35,
    TASK_SPRAY_PICKUP_LAST = 84,
    SPRAY_PICKUP_TEXTURE = 10
};

/* a can flies toward the screen's lower left corner. it draws through a screen
 * centered on the can, then restores the game's screen */
#define SCREEN_DISTANCE 415
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480
#define SCREEN_CENTER_X 320
#define SCREEN_CENTER_Y 240

void init_spray_pickup(SprayPickup *item, unsigned angle_degrees);
void update_spray_pickup(SprayPickup *item);
void draw_spray_pickup(SprayPickup *item);
void destroy_spray_pickup(Task *task);

#ifdef NONMATCHING
static void init_spray_pickup_cb(Task *task, void *arg)
{
    init_spray_pickup((SprayPickup *)task, (unsigned)(uintptr_t)arg);
}
static void update_spray_pickup_cb(Task *task)
{
    update_spray_pickup((SprayPickup *)task);
}
static void draw_spray_pickup_cb(Task *task)
{
    draw_spray_pickup((SprayPickup *)task);
}
#endif

void create_spray_pickup(Task *parent, int angle_degrees)
{
    int id = find_free_task_id(TASK_SPRAY_PICKUP_FIRST, TASK_SPRAY_PICKUP_LAST);
#ifdef NONMATCHING
    if (id < 0 || !parent || !find_task(TASK_PLAYER) ||
        !find_task(TASK_CAMERA)) {
        sync_spray_count();
        return;
    }
    create_task_with_arg(parent, update_spray_pickup_cb, draw_spray_pickup_cb,
                         init_spray_pickup_cb, destroy_spray_pickup,
                         sizeof(SprayPickup), id,
                         (void *)(uintptr_t)(unsigned)angle_degrees, 0);
#else
    /* @bug id isn't tested. with every pickup ID taken, the original passes
     * register_task an ID of -1 */
    create_task_with_arg(parent, (TaskCallback)update_spray_pickup,
                         (TaskCallback)draw_spray_pickup,
                         (TaskInit)init_spray_pickup, destroy_spray_pickup,
                         sizeof(SprayPickup), id, (void *)angle_degrees, 0);
#endif
}

void init_spray_pickup(SprayPickup *item, unsigned angle_degrees)
{
    Vec3 position;
    float saved[4][4];
    SpritePoint screen;
    Player *player;
    PlayerView *view;

    item->state = PICKUP_START;
    clear_effect_motion(&item->motion);
    player = (Player *)find_task(TASK_PLAYER);
    view = (PlayerView *)find_task(TASK_CAMERA);
#ifdef NONMATCHING
    if (!player || !view) {
        item->state = PICKUP_ARRIVE;
        return;
    }
#endif
    position.x = player->position.x;
    position.y = player->position.y + PICKUP_LAUNCH_HEIGHT;
    position.z = player->position.z;
    njGetMatrix(MATRIX_ARG(saved));
    njPushMatrix(0);
    njSetCamera(&view->main);
    njProjectScreen(0, &position, &screen);
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(saved));
    item->motion.position.x = screen.x;
    item->motion.position.y = screen.y;
    item->motion.position.z = PICKUP_LAUNCH_Z;
    item->target.x = 0;
    item->target.y = SCREEN_HEIGHT;
    item->target.z = gauge_position.z;
    item->model_angle_x = 0;
    item->launch_angle = angle_degrees * (float)ANGLE_FULL_TURN / 360.0F;
}

void update_spray_pickup(SprayPickup *item)
{
#ifdef JGR_PAL50
    const float arrival_depth = -6.0F;
#else
    const float arrival_depth = -5.0F;
#endif
    Vec3 force, target;
    switch (item->state) {
    case PICKUP_START:
        item->state = PICKUP_LAUNCH;
        break;
    case PICKUP_LAUNCH:
        spray_launch_vector.x = spray_launch_force * njCos(item->launch_angle);
        spray_launch_vector.y = spray_launch_force * njSin(item->launch_angle);
        spray_launch_vector.z = 0;
        add_effect_force(&item->motion, &spray_launch_vector);
        item->state = PICKUP_FLY;
        break;
    case PICKUP_FLY:
        target.x = item->target.x;
        target.y = item->target.y;
        target.z = item->target.z;
        effect_spring_force(&force, &target, &item->motion,
                            spray_spring_stiffness);
        add_effect_force(&item->motion, &force);
        advance_effect_motion(&item->motion);
#ifdef NONMATCHING
        item->model_angle_x =
            (int)((unsigned)item->model_angle_x + (unsigned)spray_spin_step);
#else
        item->model_angle_x += spray_spin_step;
#endif
        if (item->motion.position.z >= arrival_depth) {
#if defined(JGR_JP) || defined(JGR_EU)
            item->motion.position.z = arrival_depth;
#endif
            item->state = PICKUP_ARRIVE;
        }
        break;
    case PICKUP_ARRIVE:
        sync_spray_count();
        delete_task(&item->task);
        break;
    }
    item->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(item->task.matrix));
}

void draw_spray_pickup(SprayPickup *item)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    Vec3 input, light;

    screen.dist = SCREEN_DISTANCE;
    screen.w = SCREEN_WIDTH;
    screen.h = SCREEN_HEIGHT;
    screen.cx = item->motion.position.x;
    screen.cy = item->motion.position.y;
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njControl3D(0);
    input.x = light_source.x;
    input.y = light_source.y;
    input.z = light_source.z;
    njCalcVector(0, &input, &light);
    set_chunk_light_direction(light.x, light.y, light.z);
    set_chunk_light_intensity(light_intensity, light_ambient);
    set_chunk_light_colors(light_color, light_dark_color);
    njSetTexture(effect_texture(SPRAY_PICKUP_TEXTURE));
    njPushMatrix(0);
    njInitView(&view);
    njSetView(&view);
    njTranslate(0, 0, 0, item->motion.position.z);
    njRotateX(0, item->model_angle_x);
    draw_toon_object(player_effect_models[EFFECT_SPRAY_PICKUP]);
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, SCREEN_DISTANCE, SCREEN_CENTER_X,
                     SCREEN_CENTER_Y);
    njSetScreen(&screen);
    request_camera_restore();
}

void destroy_spray_pickup(Task *task)
{
    (void)task;
}
