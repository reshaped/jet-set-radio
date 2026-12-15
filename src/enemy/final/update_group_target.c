#include "event/attract.h"
#include "stages/models.h"
#include "timing.h"
#include "motion/stack.h"
#include "draw/matrix.h"
#include "sound/effect_call.h"
#include "collision/motion_call.h"
#include "enemy/final/stagelast_group.h"
#include "enemy/final/stagelast_set00.h"
#include "motion/bake.h"
#include "motion/allocate.h"

/* groups 1 and 3 keep their moving sound playing until overlay_frame
 * reaches this */
#define MOVING_SOUND_END 259.0F

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif

void update_group_target(GroupTarget *group)
{
    int index = group->index;
    if ((index & 1) && group->overlay_frame < MOVING_SOUND_END) {
        if (group->moving_sound) {
            if (group->moving_sound->finished) {
                delete_task(&group->moving_sound->task);
                group->moving_sound = 0;
            } else {
                position_effect(group->moving_sound,
                                vec_at(stagelast_group_sound_positions, index));
            }
        } else {
            START_EFFECT(group->moving_sound, 0, &group->task,
                         vec_at(stagelast_group_sound_positions, index), 17,
                         13);
        }
    }
    if (++group->frame >= group->motion->frames) {
        group->frame = 0;
    }
    if (queue_busy) {
        return;
    }
    REGISTER_MOTION(collision_call, group->collision, group->collision_motion,
                    group->frame, &group->hits, group->task.id);
    group->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(group->task.matrix));
    if (!group->target->completed) {
        group->effect_frame += MOTION_STEP;
        if (group->effect_frame >= group->effect_motion->frames) {
            group->effect_frame -= group->effect_motion->frames;
        }
    } else if (++group->delay > 3 * GAME_TICKS_PER_SECOND) {
        Motion *base = group->base;
        if (!base) {
            group->base = group->motion;
            group->motion = allocate_motion(group->model, group->base, 1);
            group->overlay = stagelast_group_overlays[group->index];
            group->base_frame = group->frame;
            group->overlay_frame = 0;
            group->collision_base = group->collision_motion;
            group->collision_motion = allocate_motion(group->alternate_model,
                                                      group->collision_base, 1);
            group->collision_overlay =
                stagelast_group_collision_overlays[group->index];
            ++stagelast_phase;
            if (!attract_playback) {
                group->completion_sound = play_effect(
                    0, &group->task, &group->target->center, 17, 14, -1);
            }
        } else if (stagelast_phase >= FINAL_PREPARE_CLEAR) {
            delete_task(&group->task);
        } else {
            if (++group->base_frame >= base->frames) {
                group->base_frame = 0;
            }
            if (++group->overlay_frame >= group->overlay->frames) {
                group->overlay_frame = group->overlay->frames - 1;
                delete_task(&group->task);
            }
        }
#ifdef __MWERKS__
        push_motion(group->overlay);
        layer_call()(group->model, group->motion, 0, group->base,
                     group->base_frame, group->overlay_frame);
        pop_argument();
#else
        bake_layers(group->model, group->motion, 0, group->base,
                    group->base_frame, group->overlay, group->overlay_frame);
#endif
        bake_layers(group->alternate_model, group->collision_motion, 0,
                    group->collision_base, group->base_frame,
                    group->collision_overlay, group->overlay_frame);
        group->frame = 0;
        if (group->completion_sound) {
            if (group->completion_sound->finished) {
                delete_task(&group->completion_sound->task);
                group->completion_sound = 0;
            } else {
                position_effect(group->completion_sound,
                                &group->target->center);
            }
        }
    }
    motion_matrices(group->model, group->motion, group->frame,
                    stagelast_group_joints);
    njPushMatrixEx();
    njSetMatrix(0, MATRIX_ARG(stagelast_group_joints[0].matrix));
    transform_target(group->target);
    if (!group->target->completed) {
        update_target_instance(group->target, 0);
    }
    njPopMatrixEx();
}
