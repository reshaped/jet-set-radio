#include "timing.h"
#include "effect/player_effects.h"
#include "motion/angles.h"
#include "effect/effect_skate.h"

typedef struct {
    Task task;
    Vec3 position;
    Angles rotation;
    float size, speed;
    Model *model;
    Motion *motion;
    float frame;
} SkateSpark;

void init_skate_spark(Task *task, void *arg);
void update_skate_spark(Task *task);
void draw_skate_spark(Task *task);
void capture_skate_spark(Task *task, Command *command);
void render_skate_spark(Command *command);

#define EMITTER(task) ((SkateEmitter *)(task))
#define SPARK(task) ((SkateSpark *)(task))

/* skate_spark_frames[side]. CodeWarrior's arm spells the offset,
 * side * sizeof(EffectFrames), as (side * 8 - side) * 4 */
static inline EffectFrames *spark_frames(int side)
{
#ifdef __MWERKS__
    return (EffectFrames *)((char *)skate_spark_frames +
                            ((side << 3) - (unsigned)side) * 4);
#else
    return &skate_spark_frames[side];
#endif
}

void init_skate_emitter(Task *task, void *arg)
{
    EMITTER(task)->side = (int)arg;
}

void update_skate_emitter(Task *task)
{
    Player *player = (Player *)task->parent;
    unsigned frame;
    /* the original reads the parent unchecked */
#ifdef NONMATCHING
    if (!player) {
        return;
    }
#endif
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        return;
    }
    if (player) {
        /* the original reads spark_frames(side)->active[frame] whatever side
         * and frame are. the port's arm requires each to index its array */
#ifdef NONMATCHING
        if (!(player->motion_frame >= 0 &&
              player->motion_frame < SKATE_FRAME_COUNT) ||
            (unsigned)EMITTER(task)->side >= 2) {
            return;
        }
#endif
        frame = (unsigned)player->motion_frame;
        if ((player->motion == ACTION_SKATE ||
             player->motion == ACTION_SPRINT) &&
            player->boost_timer &&
            spark_frames(EMITTER(task)->side)->active[frame] &&
            !player->in_water) {
            Task *parent;
            int id;
            EMITTER(task)->position =
                *vec_at(&player->skate_effect_points[2], EMITTER(task)->side);
            EMITTER(task)->speed = player->speed / SPEED_KMH(25);
            if (EMITTER(task)->speed > 1.0F) {
                EMITTER(task)->speed = 1.0F;
            }
            if (EMITTER(task)->speed < -1.0F) {
                EMITTER(task)->speed = -1.0F;
            }
            EMITTER(task)->size = EMITTER(task)->speed < 0
                                      ? -EMITTER(task)->speed
                                      : EMITTER(task)->speed;
            EMITTER(task)->rotation.x = player->angle_x;
            EMITTER(task)->rotation.z = player->angle_z;
            EMITTER(task)->rotation.y = player->angle;
            parent = find_task(TASK_HUD_ROOT);
            id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                                   TASK_PLAYER_EFFECT_LAST);
            if (id >= 0 && parent) {
                create_task_with_arg(parent, update_skate_spark,
                                     draw_skate_spark, init_skate_spark, 0,
                                     sizeof(SkateSpark), id, task, 0);
            }
        }
    }
}

void init_skate_spark(Task *task, void *arg)
{
    SPARK(task)->position = EMITTER(arg)->position;
    SPARK(task)->rotation.x = EMITTER(arg)->rotation.x;
    SPARK(task)->rotation.z = EMITTER(arg)->rotation.z;
    SPARK(task)->rotation.y = EMITTER(arg)->rotation.y;
    SPARK(task)->size = EMITTER(arg)->size;
    SPARK(task)->speed = EMITTER(arg)->speed;
    SPARK(task)->model = player_effect_models[EFFECT_SKATE_SPARK];
    SPARK(task)->motion = player_effect_motions[EFFECT_SKATE_SPARK];
    SPARK(task)->frame = 0;
    if (EMITTER(arg)->task.parent->id == TASK_PLAYER) {
        setup_task_work(task, WORK_FOLLOW, EMITTER(arg)->task.parent->id);
    } else {
        setup_task_work(task, WORK_FOLLOW_AND_REPEAT,
                        EMITTER(arg)->task.parent->id);
    }
}

void update_skate_spark(Task *task)
{
    float size = SPARK(task)->size;
    float speed = SPARK(task)->speed;
    njPushMatrixEx();
    njTranslateEx(&SPARK(task)->position);
    rotate_x(SPARK(task)->rotation.x);
    rotate_z(SPARK(task)->rotation.z);
    rotate_y(SPARK(task)->rotation.y + ANGLE_HALF_TURN);
    scale_matrix(size, size, speed);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
    if (advance_motion(SPARK(task)->motion, &SPARK(task)->frame, MOTION_STEP,
                       MOTION_CLAMP)) {
        delete_task(task);
    } else {
        create_command(task, render_skate_spark, capture_skate_spark, 0,
                       sizeof(SkateCommand));
    }
}

void draw_skate_spark(Task *task)
{
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {
        njControl3D(0);
        DRAW_SKATE(SPARK(task), MESH_EASY);
    }
}

void capture_skate_spark(Task *task, Command *command)
{
    SkateCommand *cmd = (SkateCommand *)command;
    cmd->model = SPARK(task)->model;
    cmd->motion = SPARK(task)->motion;
    cmd->frame = SPARK(task)->frame;
}

void render_skate_spark(Command *command)
{
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {
        njControl3D(0);
        DRAW_SKATE((SkateCommand *)command, MESH_EASY);
    }
}
