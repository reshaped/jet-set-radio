#include "timing.h"
#include "effect/player_effects.h"
#include "motion/angles.h"
#include "effect/effect_skate.h"

void capture_grind_effect(Task *task, Command *command);
void render_grind_effect(Command *command);

void init_grind_effect(Task *task, void *arg)
{
    if (task->parent && task->parent->id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, task->parent->id);
    }
    ((GrindEffect *)task)->side = (int)arg;
    ((GrindEffect *)task)->frame = 0;
    ((GrindEffect *)task)->model = player_effect_models[EFFECT_SKATE_SPARK];
    ((GrindEffect *)task)->motion = player_effect_motions[EFFECT_SKATE_SPARK];
}

void update_grind_effect(Task *task)
{
    GrindEffect *effect = (GrindEffect *)task;
    Player *player;
    int skate_mask;
    Vec3 point;
    float speed, size;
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
        /* the original goes on past delete_task. so on a finished skater's tick
         * the sparks can still record a command */
#ifdef NONMATCHING
        return;
#endif
    }

    if (player) {
        if (player->action_motion_flags & PLAYER_MOTION_GRIND) {
            if (player->alternate_tricks) {
                skate_mask = grind_skate_masks
                    [player->alternate_grinds[player->grind_group]];
            } else {
                skate_mask =
                    grind_skate_masks[player->grinds[player->grind_group]];
            }
        } else {
            skate_mask = 0;
        }
        if (skate_mask & (effect->side ? GRIND_SKATE_1 : GRIND_SKATE_0)) {
            point = *vec_at(player->skate_effect_points, effect->side);
            speed = player->speed / SPEED_KMH(25);
            if (speed > 1.0F) {
                speed = 1.0F;
            }
            if (speed < -1.0F) {
                speed = -1.0F;
            }
            size = speed < 0 ? -speed : speed;

            njPushMatrixEx();
            njTranslateEx(&point);
            rotate_x(player->body_angles.x);
            rotate_z(player->body_angles.z);
            rotate_y(player->body_angles.y + ANGLE_HALF_TURN);
            scale_matrix(size, size, speed);
            task->flags |= TASK_MATRIX;
            njGetMatrix(MATRIX_ARG(task->matrix));
            njPopMatrixEx();

            advance_motion(effect->motion, &effect->frame, MOTION_STEP,
                           MOTION_LOOP);
            effect->visible = 1;
            create_command(task, render_grind_effect, capture_grind_effect, 0,
                           sizeof(SkateCommand));
        }
    }
}

SKATE_CALLBACKS(GrindEffect, MESH_EASY, draw_grind_effect, capture_grind_effect,
                render_grind_effect)
