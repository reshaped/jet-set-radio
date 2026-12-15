#include "timing.h"
#include "enemy/tank/tank.h"
#include "motion/vector.h"
#include "enemy/tank/effect.h"
#include "collision/contact.h"

#define EFFECT(task) ((TankEffect *)(task))

static void init_tank_effect(Task *task);
static void destroy_tank_effect(Task *task);
static void update_tank_effect(Task *task);

void create_tank_effect(Task *parent, Vec3 *position, Vec3 *target)
{
    TankEffect *effect = (TankEffect *)create_task(
        parent, update_tank_effect, 0, init_tank_effect, destroy_tank_effect,
        sizeof(TankEffect), allocate_effect_id(), 0);
    effect->position = *position;
    effect->target = *target;
}

static void init_tank_effect(Task *task)
{
    EFFECT(task)->state = TANK_EFFECT_START;
    EFFECT(task)->flags = ENEMY_HIDDEN;
    EFFECT(task)->ticks = 0;
    EFFECT(task)->segment = create_segment(task->id);
    EFFECT(task)->segment->tag = 63;
    EFFECT(task)->body = create_body(16, 8, 0, &tank_sphere_model);
}

static void destroy_tank_effect(Task *task)
{
    free_segment(EFFECT(task)->segment);
    free_body(EFFECT(task)->body);
    free_effect_id(task->id);
}

static void update_tank_effect(Task *task)
{
    tank_effect_steps[EFFECT(task)->state](task);
    njPushMatrixEx();
    njTranslateEx(&EFFECT(task)->position);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_tank_effect(task);
    njPopMatrixEx();
}

void start_tank_effect(Task *task)
{
    Vec3 delta = EFFECT(task)->target;
    njSubVector(&delta, &EFFECT(task)->position);
    if (delta.x == 0.0F && delta.y == 0.0F && delta.z == 0.0F) {
        delete_task(task);
        return;
    }
    EFFECT(task)->direction = delta;
    EFFECT(task)->speed = njUnitVector(&EFFECT(task)->direction) /
                          (GAME_TICKS_PER_SECOND * 0.5F - 1);
    EFFECT(task)->segment_hits = 0;
    EFFECT(task)->body_hits = 0;
    EFFECT(task)->state = TANK_EFFECT_FLIGHT;
}
