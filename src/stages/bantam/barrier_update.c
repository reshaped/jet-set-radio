#include "player/player.h"
#include "stages/bantam/gate.h"
#include "stages/prop_direction.h"
#include "collision/motion_call.h"
#include "stages/bantam/overrides.h"
#include "stages/prop_callbacks.h"

#define QUEUE_DISTANCE_SQ 40000.0F
#define COLLISION_DISTANCE_SQ 2500.0F

void update_stage5_barrier(Task *task)
{
    Stage5Barrier *prop = (Stage5Barrier *)task;
    Vec3 axis, facing;
    Vec3 *velocity;
    Player *player;
    float distance;

    axis = stage5_barrier_axis.axis;
    switch (prop->state) {
    case TRIGGER_START:
        prop->state = TRIGGER_IDLE;
        break;
    case TRIGGER_IDLE:
        if (prop->hits) {
            if (prop->hits->id == TASK_PLAYER + 1) {
                player = (Player *)find_task(TASK_PLAYER + 1);
                /* @bug a hit from the second skater, TASK_PLAYER + 1, whose
                 * task is gone leaves velocity unset in the original. the
                 * port takes the stage velocity */
                if (player) {
                    velocity = &player->velocity;
                }
#ifndef __MWERKS__
                else {
                    velocity = get_stage_velocity();
                }
#endif
            } else {
                velocity = get_stage_velocity();
            }
            prop_facing(&axis, &prop->rotation, &facing);
            prop->scale.z = vector_dot(velocity, &facing) > 0
                                ? fabsf(prop->scale.z)
                                : -fabsf(prop->scale.z);
            if (!attract_playback) {
                play_stage5_effect(task, prop->sound, &prop->position);
            }
            prop->state = TRIGGER_PLAY;
        }
        break;
    case TRIGGER_PLAY:
        advance_prop(&prop->frame, &prop->motion, &prop->state, 0.5F,
                     MOTION_STEP);
        break;
    case TRIGGER_HOLD:
        delete_task(task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    distance = stage_reference_distance_sq(&prop->position);
    if (distance < QUEUE_DISTANCE_SQ) {
        queue_prop_draw(task, prop->textures, prop->model, prop->motion,
                        prop->frame);
    }
    /* the second skater also brings the barrier's body into range */
    player = (Player *)find_task(TASK_PLAYER + 1);
    if (player) {
        float second_skater_distance_sq;
        float z = player->position.z - prop->position.z;
        float x = player->position.x - prop->position.x;
        float y = player->position.y - prop->position.y;
        second_skater_distance_sq = x * x + y * y + z * z;
        if (second_skater_distance_sq < distance) {
            distance = second_skater_distance_sq;
        }
    }
    if (distance < COLLISION_DISTANCE_SQ) {
        REGISTER_MOTION(body_track_call, prop->body, 0, 0, &prop->hits,
                        task->id);
    }
    njPopMatrixEx();
}
