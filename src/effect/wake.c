#include "timing.h"
#include "runtime.h"
#include "motion/angles.h"
#include "effect/player_effects.h"
#include "effect/skate_trail.h"
#include "effect/effect_skate.h"

typedef struct {
    WakeSource source;
    Model *model;
    Motion *motion;
    float frame;
} Wake;

void init_wake(Task *, void *);
void update_wake(Task *);
void draw_wake(Task *);
void capture_wake(Task *, Command *);
void render_wake(Command *);
void capture_moving_wake(Task *, Command *);
void render_moving_wake(Command *);

#define SOURCE(task) ((WakeSource *)(task))
#define WAKE(task) ((Wake *)(task))
#define MOVING(task) ((MovingWake *)(task))

void update_wake_source(Task *task)
{
    Player *player = (Player *)task->parent;
    Task *owner = find_task(TASK_HUD_ROOT);
    if (player && owner && player->in_water) {
        float speed;
        SOURCE(task)->position = player->ground_point;
        SOURCE(task)->angle = player->angle;
        speed = player->speed;
        if (speed < 0) {
            speed = -speed;
        }
        speed /= SPEED_KMH(20);
        if (speed > 0.5F) {
            int id;
            SOURCE(task)->scale.x = speed + rand() / RAND_RANGE;
            SOURCE(task)->scale.y = speed + rand() / RAND_RANGE;
            SOURCE(task)->scale.z = 1.0F;
            id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                                   TASK_PLAYER_EFFECT_LAST);
            if (id >= 0) {
                create_task_with_arg(owner, update_wake, draw_wake, init_wake,
                                     0, sizeof(Wake), id, task, 0);
            }
        }
    }
}

void init_wake(Task *task, void *arg)
{
    WakeSource *source = arg;
    WAKE(task)->model = player_effect_models[EFFECT_WAKE];
    WAKE(task)->motion = player_effect_motions[EFFECT_WAKE];
    WAKE(task)->frame = 0;
    SOURCE(task)->position = source->position;
    SOURCE(task)->angle = source->angle;
    SOURCE(task)->scale = source->scale;
    if (source->task.parent->id == TASK_PLAYER) {
        setup_task_work(task, WORK_FOLLOW, source->task.parent->id);
    } else {
        setup_task_work(task, WORK_FOLLOW_AND_REPEAT, source->task.parent->id);
    }
}

void update_wake(Task *task)
{
    njPushMatrixEx();
    njTranslateEx(&SOURCE(task)->position);
    rotate_y(SOURCE(task)->angle + ANGLE_HALF_TURN);
    njScaleEx(&SOURCE(task)->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
    if (advance_motion(WAKE(task)->motion, &WAKE(task)->frame, MOTION_STEP,
                       MOTION_CLAMP)) {
        delete_task(task);
        return;
    }
    create_command(task, render_wake, capture_wake, 0, sizeof(SkateCommand));
}

#define WAKE_CALLBACKS(Type, draw, capture, render)                            \
    void draw(Task *task)                                                      \
    {                                                                          \
        if (origin_visible(25, 500)) {                                         \
            njControl3D(0);                                                    \
            DRAW_SKATE((Type *)task, MESH_EASY);                               \
        }                                                                      \
    }                                                                          \
                                                                               \
    void capture(Task *task, Command *command)                                 \
    {                                                                          \
        SkateCommand *cmd = (SkateCommand *)command;                           \
        cmd->model = ((Type *)task)->model;                                    \
        cmd->motion = ((Type *)task)->motion;                                  \
        cmd->frame = ((Type *)task)->frame;                                    \
    }                                                                          \
                                                                               \
    void render(Command *command)                                              \
    {                                                                          \
        if (origin_visible(25, 500)) {                                         \
            njControl3D(0);                                                    \
            DRAW_SKATE((SkateCommand *)command, MESH_EASY);                    \
        }                                                                      \
    }

WAKE_CALLBACKS(Wake, draw_wake, capture_wake, render_wake)

#pragma opt_propagation off
void init_moving_wake(Task *task, void *arg)
{
    SkateTrail *source = arg;
    MovingWake *wake = MOVING(task);
    wake->model = player_effect_models[EFFECT_WAKE];
    wake->motion = player_effect_motions[EFFECT_WAKE];
    wake->frame = 0;
    wake->position = source->position;
    wake->velocity.x = source->position.x - source->previous.x;
    wake->velocity.y = source->position.y - source->previous.y;
    wake->velocity.z = source->position.z - source->previous.z;
    wake->speed = njScalor(&wake->velocity) / SPEED_KMH(20);
    if (source->task.parent->id == TASK_PLAYER) {
        setup_task_work(task, WORK_FOLLOW, source->task.parent->id);
    } else {
        setup_task_work(task, WORK_FOLLOW_AND_REPEAT, source->task.parent->id);
    }
}

#pragma opt_propagation reset
void update_moving_wake(Task *task)
{
    float scale;
    njPushMatrixEx();
    njTranslateEx(&MOVING(task)->position);
    scale = MOVING(task)->speed + rand() / RAND_RANGE * 0.5F;
    scale_matrix(scale, scale, scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
    if (advance_motion(MOVING(task)->motion, &MOVING(task)->frame, MOTION_STEP,
                       MOTION_CLAMP)) {
        delete_task(task);
        return;
    }
    create_command(task, render_moving_wake, capture_moving_wake, 0,
                   sizeof(SkateCommand));
    MOVING(task)->position.x += MOVING(task)->velocity.x;
    MOVING(task)->position.y += MOVING(task)->velocity.y;
    MOVING(task)->position.z += MOVING(task)->velocity.z;
}

WAKE_CALLBACKS(MovingWake, draw_moving_wake, capture_moving_wake,
               render_moving_wake)
