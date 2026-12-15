#include "timing.h"
#include "draw/chunk_light.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "effect/effect_motion.h"
#include "sound/effect_ids.h"
#include "sound/playback.h"
#include "player/player_assets.h"
#include "effect/player_effect_assets.h"
#include "enemy/rivals/scene_trio.h"

/* a pickup in flight from a trio to its throw target */
typedef struct {
    Task task;
    /* timer counts the ticks in flight */
    unsigned short state, timer;
    Vec3 position, target;
    /* speed is along direction, the unit vector toward target in x and z */
    float speed, vertical_speed;
    Angles rotation;
    Vec3 direction;
    /* emit_stage_effect's kind for the pickup at target */
    int kind;
    Model *model;
    TextureList *textures;
    /* nothing sets sound, so the sound code in update_thrown_model never
     * runs */
    SoundEffect *sound;
} ThrownModel;

void init_thrown_model(Task *, void *);
void destroy_thrown_model(Task *);
void update_thrown_model(Task *);
void draw_thrown_model(Task *);

#define THROWN(task) ((ThrownModel *)(task))

/* a thrown model rises at LAUNCH_SPEED decimetres a tick. it loses
 * FLIGHT_GRAVITY of that speed each tick, and falls no faster than
 * MAX_FALL_SPEED */
#define LAUNCH_SPEED 2
#define FLIGHT_GRAVITY 0.2F
#define MAX_FALL_SPEED 2
/* RISE_TICKS is LAUNCH_SPEED / FLIGHT_GRAVITY, the ticks a throw takes to the
 * top of its arc. ARC_TICKS is twice that, which brings it back down to its
 * launch height */
#define RISE_TICKS 10
#define ARC_TICKS 20
/* a throw lands once it is within 3 decimetres of its target in x and z */
#define LANDING_RANGE_SQUARED 9

void throw_scene_model(Vec3 *from, Vec3 *target, int type)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    ThrownModel *model;
    if (type < THROW_SPRAY_ONE || type > THROW_HEALTH_LARGE || !parent) {
        return;
    }
    model = (ThrownModel *)create_task_with_arg(
        parent, update_thrown_model, draw_thrown_model, init_thrown_model,
        destroy_thrown_model, sizeof(ThrownModel), allocate_effect_id(),
        (void *)type, 0);
    model->position = *from;
    model->target = *target;
    model->kind = throw_pickup_kinds[(unsigned)(type - THROW_SPRAY_ONE)];
}

void init_thrown_model(Task *task, void *arg)
{
    switch ((int)arg) {
    case THROW_SPRAY_ONE:
        THROWN(task)->model = player_effect_models[EFFECT_SPRAY_PICKUP];
        THROWN(task)->textures = effect_texture(8);
        break;
    case THROW_SPRAY_FIVE:
        THROWN(task)->model = player_effect_models[11];
        THROWN(task)->textures = effect_texture(9);
        break;
    /* both health pickups fly as the large one */
    case THROW_HEALTH_SMALL:
        THROWN(task)->model = player_effect_models[EFFECT_LARGE_HEALTH];
        THROWN(task)->textures = effect_texture(EFFECT_LARGE_HEALTH);
        break;
    case THROW_HEALTH_LARGE:
        THROWN(task)->model = player_effect_models[EFFECT_LARGE_HEALTH];
        THROWN(task)->textures = effect_texture(EFFECT_LARGE_HEALTH);
        break;
    }
}

void destroy_thrown_model(Task *task)
{
    free_effect_id(task->id);
}

void update_thrown_model(Task *task)
{
    if (THROWN(task)->sound) {
        if (THROWN(task)->sound->finished) {
            delete_task(&THROWN(task)->sound->task);
            THROWN(task)->sound = 0;
        } else {
            position_effect(THROWN(task)->sound, &THROWN(task)->position);
        }
    }
    thrown_model_steps[THROWN(task)->state](task);
    njPushMatrixEx();
    njTranslateEx(&THROWN(task)->position);
    njRotateEx(&THROWN(task)->rotation, 0);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
}

void draw_thrown_model(Task *task)
{
    njControl3D(0);
    njSetTexture(THROWN(task)->textures);
    draw_toon_object(THROWN(task)->model);
}

#pragma opt_common_subs off
void thrown_model_launch(Task *task)
{
    float ticks, distance;
    THROWN(task)->direction = THROWN(task)->target;
    njSubVector(&THROWN(task)->direction, &THROWN(task)->position);
    THROWN(task)->direction.y = 0;
    distance = game_sqrt(THROWN(task)->direction.x * THROWN(task)->direction.x +
                         THROWN(task)->direction.z * THROWN(task)->direction.z);
    if (distance <= 0) {
        THROWN(task)->state = THROWN_IMPACT;
        return;
    }
    njUnitVector(&THROWN(task)->direction);
    THROWN(task)->vertical_speed = LAUNCH_SPEED;
    /* ticks estimates the flight, and speed covers the distance in that many
     * ticks */
    if (THROWN(task)->position.y >= THROWN(task)->target.y) {
        ticks = (THROWN(task)->position.y - THROWN(task)->target.y) /
                    MAX_FALL_SPEED +
                ARC_TICKS;
    } else {
        ticks = RISE_TICKS;
        ticks += game_sqrt((THROWN(task)->target.y - THROWN(task)->position.y) *
                           2 / FLIGHT_GRAVITY);
    }
    THROWN(task)->speed = distance / ticks;
    THROWN(task)->state = THROWN_FLY;
    THROWN(task)->timer = 0;
}

void thrown_model_fly(Task *task)
{
    float dx, dz;
    THROWN(task)->position.x += THROWN(task)->direction.x * THROWN(task)->speed;
    THROWN(task)->position.z += THROWN(task)->direction.z * THROWN(task)->speed;
    THROWN(task)->position.y += THROWN(task)->vertical_speed;
    THROWN(task)->vertical_speed -= FLIGHT_GRAVITY;
    if (THROWN(task)->vertical_speed < -MAX_FALL_SPEED) {
        THROWN(task)->vertical_speed = -MAX_FALL_SPEED;
    }
    THROWN(task)->rotation.x += 0x500;
    THROWN(task)->rotation.y += 0x800;
    THROWN(task)->rotation.z += 0x1000;
    dx = THROWN(task)->position.x - THROWN(task)->target.x;
    dz = THROWN(task)->position.z - THROWN(task)->target.z;
    if (dx * dx + dz * dz < LANDING_RANGE_SQUARED ||
        ++THROWN(task)->timer > 5 * GAME_TICKS_PER_SECOND) {
        THROWN(task)->state = THROWN_IMPACT;
    }
}

void thrown_model_impact(Task *task)
{
    emit_stage_effect(&THROWN(task)->target, THROWN(task)->kind);
    delete_task(task);
}
