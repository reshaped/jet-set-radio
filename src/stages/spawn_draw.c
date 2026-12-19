#include "stages/view.h"
#include "draw/ninja_state.h"
#include "draw/material.h"
#include "stages/spawn_task.h"
#if defined(DREAMCAST) && defined(NONMATCHING) && SHINE_SCENERY
#include "draw/matrix.h"
#include <traffic.h>
static inline void run_spawn_draw(SpawnTask *child)
{
    if ((child->task.flags & TASK_DEFER_MATRIX) && !child->task.work) {
        if (!njPushMatrixEx()) {
            return;
        }
        njMultiMatrix(0, MATRIX_ARG(child->task.matrix));
        draw_spawn_motion(child);
        njPopMatrixEx();
        return;
    }
    draw_spawn_motion(child);
}
#elif defined(DREAMCAST) && SHINE_SCENERY
#include <traffic.h>
#define run_spawn_draw(c) draw_spawn_motion(c)
#else
#define run_spawn_draw(c) draw_key_motion((c)->model, (c)->motion, (c)->frame)
#endif

/* squared camera distances. the near model fades out from 60 units to 25,
 * and isn't drawn nearer */
#define FADE_DISTANCE_SQ 3600.0F
#define HIDE_DISTANCE_SQ 625.0F
#define FADE_SQ_SPAN 2975.0F /* FADE_DISTANCE_SQ - HIDE_DISTANCE_SQ */

void draw_stage_spawn(SpawnTask *child)
{
    NinjaMaterial material = stage_spawn_material;
    if (stage_in_range(child->position.x, child->position.z) &&
        in_view_b(&child->position)) {
        /* while the pair pulses, its nodes draw at their own scale */
#ifdef NONMATCHING
        unsigned left_scale = 0, right_scale = 0;
        if (child->pulse) {
            left_scale = child->left->flags & MODEL_UNIT_SCALE;
            right_scale = child->right->flags & MODEL_UNIT_SCALE;
            child->left->flags &= ~MODEL_UNIT_SCALE;
            child->right->flags &= ~MODEL_UNIT_SCALE;
        }
#else
        if (child->pulse) {
            child->left->flags &= ~MODEL_UNIT_SCALE;
            child->right->flags &= ~MODEL_UNIT_SCALE;
        }
#endif
        apply_cell_lighting();
        njSetTexture(child->textures);
        if (child->model == child->near_model) {
            float distance = camera_distance_squared(&child->position);
            if (distance < HIDE_DISTANCE_SQ) {
#ifdef NONMATCHING
                /* The next spawn can draw the same pair without a pulse. */
                goto restore_scale;
#else
                return;
#endif
            }
            if (distance < FADE_DISTANCE_SQ) {
                material.alpha = -(FADE_DISTANCE_SQ - distance) / FADE_SQ_SPAN;
            }
            njControl3D(NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR |
                        NJD_CONTROL_3D_OFFSET_MATERIAL);
            njSetConstantAttr(-1, NJD_FST_UA);
            set_constant_material(&material);
            run_spawn_draw(child);
        } else {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            run_spawn_draw(child);
        }
#ifdef NONMATCHING
    restore_scale:
        if (child->pulse) {
            child->left->flags |= left_scale;
            child->right->flags |= right_scale;
        }
#else
        if (child->pulse) {
            child->left->flags |= MODEL_UNIT_SCALE;
            child->right->flags |= MODEL_UNIT_SCALE;
        }
#endif
    }
}
