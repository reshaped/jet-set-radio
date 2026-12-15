#include "stages/view.h"
#include "draw/ninja_state.h"
#include "draw/material.h"
#include "stages/spawn_task.h"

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
        if (child->pulse) {
            child->left->flags &= ~MODEL_UNIT_SCALE;
            child->right->flags &= ~MODEL_UNIT_SCALE;
        }
        apply_cell_lighting();
        njSetTexture(child->textures);
        if (child->model == child->near_model) {
            float distance = camera_distance_squared(&child->position);
            if (distance < HIDE_DISTANCE_SQ) {
                return;
            }
            if (distance < FADE_DISTANCE_SQ) {
                material.alpha = -(FADE_DISTANCE_SQ - distance) / FADE_SQ_SPAN;
            }
            njControl3D(NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR |
                        NJD_CONTROL_3D_OFFSET_MATERIAL);
            njSetConstantAttr(-1, NJD_FST_UA);
            set_constant_material(&material);
            draw_key_motion(child->model, child->motion, child->frame);
        } else {
            njControl3D(NJD_CONTROL_3D_SHADOW);
            draw_key_motion(child->model, child->motion, child->frame);
        }
        if (child->pulse) {
            child->left->flags |= MODEL_UNIT_SCALE;
            child->right->flags |= MODEL_UNIT_SCALE;
        }
    }
}
