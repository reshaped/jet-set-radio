#include "motion/angles.h"
#include "draw/screen.h"
#include "effect/effect_motion.h"
#include "draw/chunk_light.h"
#include "draw/matrix.h"
#include "menu/menu_render.h"
#include "player/player_assets.h"
#include "draw/rectangle.h"
#include "hud/hud_meters.h"

typedef struct {
    Task task;
    int state;
    EffectMotion motion;
    Vec3 target;
    Angles rotation;
    Model *model;
} HealthEffect;

enum {
    HEALTH_EFFECT_TEXTURE = 18,
    HEALTH_EFFECT_SPIN_STEP = ANGLE_FULL_TURN / 6,
    HEALTH_LAUNCH_ANGLE = -1491308
};

/* a push of LAUNCH_FORCE starts a pickup. a spring of SPRING_STIFFNESS then
 * pulls it toward the screen's top left corner, at depth TARGET_Z. it arrives
 * once its depth reaches ARRIVAL_Z. it draws at MODEL_SCALE through a screen
 * centered on the pickup, then restores the game's screen */
#define LAUNCH_FORCE 100
#define SPRING_STIFFNESS 0.1F
#define TARGET_Z (-0.9F)
#define ARRIVAL_Z (-5)
#define MODEL_SCALE 0.5F
#define SCREEN_DISTANCE 415
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480
#define SCREEN_CENTER_X 320
#define SCREEN_CENTER_Y 240

HealthEffect *create_health_effect(void);
void init_health_effect(HealthEffect *effect);
void destroy_health_effect(HealthEffect *effect);
void update_health_effect(HealthEffect *effect);
void draw_health_effect(HealthEffect *effect);

#ifdef NONMATCHING
static void init_health_effect_cb(Task *task)
{
    init_health_effect((HealthEffect *)task);
}
static void update_health_effect_cb(Task *task)
{
    update_health_effect((HealthEffect *)task);
}
static void draw_health_effect_cb(Task *task)
{
    draw_health_effect((HealthEffect *)task);
}
static void destroy_health_effect_cb(Task *task)
{
    destroy_health_effect((HealthEffect *)task);
}
#endif

Task *create_small_health_effect(void)
{
    HealthEffect *effect = create_health_effect();
    if (effect) {
        effect->model = player_effect_models[EFFECT_SMALL_HEALTH];
    }
    return (Task *)effect;
}

Task *create_large_health_effect(void)
{
    HealthEffect *effect = create_health_effect();
    if (effect) {
        effect->model = player_effect_models[EFFECT_LARGE_HEALTH];
    }
    return (Task *)effect;
}

HealthEffect *create_health_effect(void)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
#ifdef NONMATCHING
    Task *parent;
    if (id < 0) {
        return 0;
    }
    parent = find_task(TASK_HUD_ROOT);
    if (!parent || !find_task(TASK_PLAYER) || !find_task(TASK_CAMERA)) {
        release_task_id(id);
        return 0;
    }
    return (HealthEffect *)create_task(
        parent, update_health_effect_cb, draw_health_effect_cb,
        init_health_effect_cb, destroy_health_effect_cb, sizeof(HealthEffect),
        id, 0);
#else
    return (HealthEffect *)create_task(
        find_task(TASK_HUD_ROOT), (TaskCallback)update_health_effect,
        (TaskCallback)draw_health_effect, (TaskCallback)init_health_effect,
        (TaskCallback)destroy_health_effect, sizeof(HealthEffect), id, 0);
#endif
}

void init_health_effect(HealthEffect *effect)
{
    Vec3 position;
    float matrix[4][4];
    SpritePoint screen;
    Player *player;
    PlayerView *view;

    effect->state = PICKUP_START;
    player = (Player *)find_task(TASK_PLAYER);
    view = (PlayerView *)find_task(TASK_CAMERA);
#ifdef NONMATCHING
    if (!player || !view) {
        clear_effect_motion(&effect->motion);
        effect->state = PICKUP_ARRIVE;
        return;
    }
#endif
    position.x = player->position.x;
    position.y = player->position.y + PICKUP_LAUNCH_HEIGHT;
    position.z = player->position.z;
    njGetMatrix(MATRIX_ARG(matrix));
    njSetCamera(&view->main);
    njProjectScreen(0, &position, &screen);
    njSetMatrix(0, MATRIX_ARG(matrix));
    clear_effect_motion(&effect->motion);
    effect->motion.position.x = screen.x;
    effect->motion.position.y = screen.y;
    effect->motion.position.z = PICKUP_LAUNCH_Z;
    effect->target.x = 0;
    effect->target.y = 0;
    effect->target.z = TARGET_Z;
    effect->rotation.x = 0;
    effect->rotation.y = 0;
    effect->rotation.z = 0;
    effect->model = player_effect_models[EFFECT_SMALL_HEALTH];
}

void destroy_health_effect(HealthEffect *effect)
{
    release_task_id(effect->task.id);
}

#pragma opt_common_subs off
void update_health_effect(HealthEffect *effect)
{
    Vec3 force, target;
    switch (effect->state) {
    case PICKUP_START:
        effect->state = PICKUP_LAUNCH;
        break;
    case PICKUP_LAUNCH:
        force.x = njCos(HEALTH_LAUNCH_ANGLE) * LAUNCH_FORCE;
        force.y = njSin(HEALTH_LAUNCH_ANGLE) * LAUNCH_FORCE;
        force.z = 0;
        add_effect_force(&effect->motion, &force);
        effect->state = PICKUP_FLY;
        break;
    case PICKUP_FLY:
        target.x = effect->target.x;
        target.y = effect->target.y;
        target.z = effect->target.z;
        effect_spring_force(&force, &target, &effect->motion, SPRING_STIFFNESS);
        add_effect_force(&effect->motion, &force);
        advance_effect_motion(&effect->motion);
#ifdef NONMATCHING
        effect->rotation.x =
            (int)((unsigned)effect->rotation.x + HEALTH_EFFECT_SPIN_STEP);
#else
        effect->rotation.x += HEALTH_EFFECT_SPIN_STEP;
#endif
        if (effect->motion.position.z >= ARRIVAL_Z) {
            effect->state = PICKUP_ARRIVE;
        }
        break;
    case PICKUP_ARRIVE:
        delete_task(&effect->task);
        break;
    }
    effect->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(effect->task.matrix));
}

void draw_health_effect(HealthEffect *effect)
{
    RenderScreen screen;
    View view;
    float matrix[4][4];
    Vec3 source, light;

    screen.dist = SCREEN_DISTANCE;
    screen.w = SCREEN_WIDTH;
    screen.h = SCREEN_HEIGHT;
    screen.cx = effect->motion.position.x;
    screen.cy = effect->motion.position.y;
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njControl3D(0);
    source.x = light_source.x;
    source.y = light_source.y;
    source.z = light_source.z;
    njCalcVector(0, &source, &light);
    set_chunk_light_direction(light.x, light.y, light.z);
    set_chunk_light_intensity(light_intensity, light_ambient);
    set_chunk_light_colors(light_color, light_dark_color);
    njSetTexture(effect_texture(HEALTH_EFFECT_TEXTURE));
    njPushMatrix(0);
    njInitView(&view);
    njSetView(&view);
    njTranslate(0, 0, 0, effect->motion.position.z);
    njRotateX(0, effect->rotation.x);
    njScale(0, MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
    if (effect->model) {
        draw_toon_object(effect->model);
    }
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, SCREEN_DISTANCE, SCREEN_CENTER_X,
                     SCREEN_CENTER_Y);
    njSetScreen(&screen);
    request_camera_restore();
}
