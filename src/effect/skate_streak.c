#include "timing.h"
#include "effect/player_effects.h"
#include "effect/effect_skate.h"

void capture_skate_streak(Task *task, Command *command);
void render_skate_streak(Command *command);

void init_skate_streak(Task *task, void *arg)
{
    Vec3 position;
    if (task->parent && task->parent->id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, task->parent->id);
    }
    ((SkateStreak *)task)->point = (int)arg;
    position = ((Player *)task->parent)->position;
    ((SkateStreak *)task)->previous = position;
    ((SkateStreak *)task)->position = position;
    ((SkateStreak *)task)->frame = 0;
    ((SkateStreak *)task)->model = player_effect_models[EFFECT_SKATE_SPARK];
    ((SkateStreak *)task)->motion = player_effect_motions[EFFECT_SKATE_SPARK];
}

#define ABS(x) ((x) < 0 ? -(x) : (x))
/* the streak model's scale for each unit its point moved since the tick
 * before */
#define STREAK_SCALE_PER_UNIT 0.2F

void update_skate_streak(Task *task)
{
    SkateStreak *effect = (SkateStreak *)task;
    Player *player;
    int yaw, pitch;
    float size;

    effect->visible = 0;
    player = (Player *)task->parent;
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
        effect->previous = effect->position;
        effect->position = *vec_at(player->points, effect->point);
        if ((player->action_motion_flags & PLAYER_MOTION_STREAK) &&
            !player->in_water &&
            vector_distance(&effect->position, &effect->previous) > 0.5F) {
            yaw = game_angle(effect->position.x - effect->previous.x,
                             effect->position.z - effect->previous.z);
            pitch = game_angle(
                effect->previous.y - effect->position.y,
                horizontal_distance(&effect->position, &effect->previous));
            size = ABS(vector_distance(&effect->position, &effect->previous)) *
                   STREAK_SCALE_PER_UNIT;

            njPushMatrixEx();
            njTranslateEx(&effect->position);
            rotate_y(yaw);
            rotate_x(pitch);
            scale_matrix(size, size, size);
            task->flags |= TASK_MATRIX;
            njGetMatrix(MATRIX_ARG(task->matrix));
            njPopMatrixEx();

            advance_motion(effect->motion, &effect->frame, MOTION_STEP,
                           MOTION_LOOP);
            effect->visible = 1;
            create_command(task, render_skate_streak, capture_skate_streak, 0,
                           sizeof(SkateCommand));
        }
    }
}

SKATE_CALLBACKS(SkateStreak, MESH_EASY, draw_skate_streak, capture_skate_streak,
                render_skate_streak)
