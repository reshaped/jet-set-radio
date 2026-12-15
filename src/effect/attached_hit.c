#include "effect/hit.h"
#include "timing.h"
#include "effect/player_effects.h"

/* create a moving wake under TASK_HUD_ROOT when that task exists and an ID is
 * free. arg is the SkateTrail that leaves it, which init_moving_wake reads */
void create_moving_wake(void *arg)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    int id;
    if (parent) {
        id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                               TASK_PLAYER_EFFECT_LAST);
        if (id >= 0) {
            create_task_with_arg(parent, update_moving_wake, draw_moving_wake,
                                 init_moving_wake, 0, sizeof(MovingWake), id,
                                 arg, 0);
        }
    }
}

typedef struct {
    Command command;
    Model *model;
    Motion *motion;
    float frame;
} AttachedCommand;

/* the attached and billboard hits share these macros. they differ in
 * INIT_ATTACHED's index and in DRAW_ATTACHED's billboard. an update deletes
 * the hit once its motion ends */
#define INIT_ATTACHED(index)                                                   \
    ((AttachedEffect *)task)->part = (unsigned)arg & HIT_PART_MASK;            \
    ((AttachedEffect *)task)->player_id = (unsigned)arg >> HIT_PLAYER_SHIFT;   \
    ((AttachedEffect *)task)->frame = 0;                                       \
    ((AttachedEffect *)task)->model = player_effect_models[index];             \
    ((AttachedEffect *)task)->motion = player_effect_motions[index];           \
    if (((AttachedEffect *)task)->player_id != TASK_PLAYER)                    \
    setup_task_work(task, WORK_REPEAT_REFERENCE,                               \
                    ((AttachedEffect *)task)->player_id)

#define UPDATE_ATTACHED(draw, init)                                            \
    AttachedEffect *effect = (AttachedEffect *)task;                           \
    Player *player;                                                            \
    Vec3 point;                                                                \
    if (advance_motion(effect->motion, &effect->frame, MOTION_STEP,            \
                       MOTION_CLAMP)) {                                        \
        delete_task(task);                                                     \
        return;                                                                \
    }                                                                          \
    player = (Player *)find_task(effect->player_id);                           \
    if (player) {                                                              \
        njPushMatrixEx();                                                      \
        point = player->effect_position;                                       \
        njTranslateEx(&point);                                                 \
        task->flags |= TASK_MATRIX;                                            \
        njGetMatrix(MATRIX_ARG(task->matrix));                                 \
        njPopMatrixEx();                                                       \
    }                                                                          \
    create_command(task, draw, init, 0, sizeof(AttachedCommand))

#define CAPTURE_ATTACHED()                                                     \
    AttachedEffect *effect = (AttachedEffect *)task;                           \
    AttachedCommand *cmd = (AttachedCommand *)command;                         \
    cmd->model = effect->model;                                                \
    cmd->motion = effect->motion;                                              \
    cmd->frame = effect->frame

/* njUnitRotPortion drops the rotation from the current matrix, so a
 * billboard's model faces the camera */
#define DRAW_ATTACHED(effect, billboard)                                       \
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {            \
        njControl3D(0);                                                        \
        if (billboard) {                                                       \
            njPushMatrixEx();                                                  \
            njUnitRotPortion(0);                                               \
        }                                                                      \
        draw_motion((effect)->model, (effect)->motion, (effect)->frame,        \
                    MESH_EASY);                                                \
        if (billboard)                                                         \
            njPopMatrixEx();                                                   \
    }

void capture_attached_hit(Task *task, Command *command);
void render_attached_hit(Command *command);

void init_attached_hit(Task *task, void *arg)
{
    INIT_ATTACHED(EFFECT_ATTACHED_HIT);
}

void update_attached_hit(Task *task)
{
    UPDATE_ATTACHED(render_attached_hit, capture_attached_hit);
}

void draw_attached_hit(Task *task)
{
    DRAW_ATTACHED((AttachedEffect *)task, 0)
}

void capture_attached_hit(Task *task, Command *command)
{
    CAPTURE_ATTACHED();
}

void render_attached_hit(Command *command)
{
    DRAW_ATTACHED((AttachedCommand *)command, 0)
}

void capture_billboard_hit(Task *task, Command *command);
void render_billboard_hit(Command *command);

void init_billboard_hit(Task *task, void *arg)
{
    INIT_ATTACHED(EFFECT_BILLBOARD_HIT);
}

void update_billboard_hit(Task *task)
{
    UPDATE_ATTACHED(render_billboard_hit, capture_billboard_hit);
}

void draw_billboard_hit(Task *task)
{
    DRAW_ATTACHED((AttachedEffect *)task, 1)
}

void capture_billboard_hit(Task *task, Command *command)
{
    CAPTURE_ATTACHED();
}

void render_billboard_hit(Command *command)
{
    DRAW_ATTACHED((AttachedCommand *)command, 1)
}
