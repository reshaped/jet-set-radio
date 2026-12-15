#include "draw/ninja_state.h"
#include "timing.h"
#include "task/demo_capture.h"
#include "runtime.h"
#include "enemy/final/stagelast_set00.h"
#include "draw/matrix.h"
#include "effect/effect_motion.h"
#include "enemy/enemy_sound.h"
#include "motion/discrete.h"
#include "task/queue.h"

/* update_set00_base cycles set02's first SET02_CYCLED_NAMES texture names
 * once texture_timer passes SET02_CYCLE_TICKS. update_set00_alternate
 * cycles set03's alike */
#define SET02_CYCLE_TICKS 10
#define SET02_CYCLED_NAMES 16
#define SET03_CYCLE_TICKS 30
#define SET03_CYCLED_NAMES 2

void finish_set00_motion_0(Set00Task *actor)
{
    actor->state = SET00_LOOP;
}

void finish_set00_motion_1(Set00Task *actor)
{
    actor->state = SET00_LOOP;
}

void advance_set00_loop(Set00Task *actor)
{
    if ((float)rand() / RAND_RANGE < 0.1F) {
        actor->state = SET00_VARIATION;
    } else {
        actor->frame = 0.0F;
    }
}

void finish_set00_variation(Set00Task *actor)
{
    actor->state = SET00_LOOP;
}

void rewind_set00_motion(Set00Task *actor)
{
    actor->frame = 0.0F;
}

void update_set00_base(Set00Task *actor)
{
    if (++actor->texture_timer > SET02_CYCLE_TICKS) {
        actor->texture_timer = 0;
        cycle_set00_textures(actor, stagelast_set02_textures,
                             SET02_CYCLED_NAMES);
    }
    if (queue_busy && stagelast_phase > FINAL_START) {
        actor->base_frame = 0;
    } else if (++actor->base_frame >= stagelast_set00_motion->frames) {
        actor->base_frame = 0;
    }
    if (++actor->left_frame >= stagelast_pair_motions[0]->frames) {
        actor->left_frame = 0;
    }
    if (++actor->right_frame >= stagelast_pair_motions[1]->frames) {
        actor->right_frame = 0;
    }
    actor->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(actor->task.matrix));
    if (!queue_busy) {
        register_collision_motion(actor->base, stagelast_set00_motion,
                                  actor->base_frame, 0, actor->task.id, 0);
        update_set00_sound(actor);
    }
    motion_matrices(stagelast_set00_model, stagelast_set00_motion,
                    actor->base_frame, stagelast_set00_targets);
}

void update_set00_alternate(Set00Task *actor)
{
    actor->state = SET00_REWIND;
    if (++actor->texture_timer > SET03_CYCLE_TICKS) {
        actor->texture_timer = 0;
        cycle_set00_textures(actor, stagelast_set03_textures,
                             SET03_CYCLED_NAMES);
    }
    njPushMatrixEx();
    njMultiMatrix(0, MATRIX_ARG(stagelast_set00_matrix));
    actor->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(actor->task.matrix));
    if (!queue_busy) {
        register_collision_motion(actor->alternate, 0, 0, 0, actor->task.id, 0);
#ifdef NONMATCHING
        if (actor->target && !actor->target->completed) {
#else
        if (!actor->target->completed) {
#endif
            actor->effect_frame += MOTION_STEP;
            if (actor->effect_frame >= actor->effect_motion->frames) {
                actor->effect_frame -= actor->effect_motion->frames;
            }
            transform_target(actor->target);
            update_target_instance(actor->target, 0);
        } else if (stagelast_phase == FINAL_PREPARE_CLEAR) {
            ++stagelast_phase;
        }
        update_set00_sound(actor);
    }
    njPopMatrixEx();
}

void draw_set00_base(Set00Task *actor)
{
    njControl3D(0);
    njSetTexture(stagelast_set00_textures);
    draw_motion_frame(stagelast_set00_model, stagelast_set00_motion,
                      actor->base_frame, MESH_SIMPLE);
    njSetTexture(stagelast_set02_textures);
    njCnkSimpleDrawObject(stagelast_set02_model);

    if (!queue_busy || stagelast_phase > FINAL_START) {
        njPushMatrixEx();
        njTranslateEx(&stagelast_set00_position);
        njSetTexture(stagelast_set17_textures);
        draw_motion_frame(stagelast_set17_model, actor->current, 0, MESH_TOON);
        njPopMatrixEx();
    }

    njPopMatrixEx();
    njPushMatrixEx();
    njMultiMatrix(0, MATRIX_ARG(stagelast_set00_joints[0]));
    njTranslateEx(&stagelast_set00_offset);
    njSetTexture(stagelast_set04_textures);
    draw_motion_frame(stagelast_set04_model, stagelast_pair_motions[0],
                      actor->left_frame, MESH_TOON);
    njSetTexture(stagelast_set06_textures);
    draw_motion_frame(stagelast_set06_model, stagelast_pair_motions[0],
                      actor->left_frame, MESH_SIMPLE);
    njPopMatrixEx();
    njPushMatrixEx();
    njMultiMatrix(0, MATRIX_ARG(stagelast_set00_joints[1]));
    njTranslateEx(&stagelast_set00_offset);
    njSetTexture(stagelast_set04_textures);
    draw_motion_frame(stagelast_set04_model, stagelast_pair_motions[1],
                      actor->right_frame, MESH_TOON);
    njSetTexture(stagelast_set06_textures);
    draw_motion_frame(stagelast_set06_model, stagelast_pair_motions[1],
                      actor->right_frame, MESH_SIMPLE);
    njPopMatrixEx();
    njPushMatrixEx();
}

void draw_set00_alternate(Set00Task *actor)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(stagelast_set01_textures);
    njCnkSimpleDrawObject(stagelast_set01_model);
    njSetTexture(stagelast_set03_textures);
    njCnkSimpleDrawObject(stagelast_set03_model);
    if (!queue_busy) {
        njTranslateEx(&stagelast_set00_position);
        njSetTexture(stagelast_set17_textures);
        draw_motion_frame(stagelast_set17_model, actor->current, 0, MESH_TOON);
#ifdef NONMATCHING
        if (!actor->target ||
            (unsigned)actor->target->object->group >= CAPTURE_SLOT_COUNT) {
            return;
        }
#endif
        njSetTexture(*capture_slots[actor->target->object->group]);
        draw_motion_frame(actor->target->model, actor->current, 0, MESH_SIMPLE);
        if (!actor->target->completed && !actor->target->active) {
            njPushMatrixEx();
            njTranslate(0, actor->target->object->marker.x,
                        actor->target->object->marker.y,
                        actor->target->object->marker.z);
            njUnitRotPortion(0);
            njScale(0, actor->target->object->scale.x,
                    -actor->target->object->scale.y,
                    -actor->target->object->scale.z);
            draw_motion(actor->effect, actor->effect_motion,
                        actor->effect_frame, MESH_SIMPLE);
            njPopMatrixEx();
        }
    }
}

void update_set00_sound(Set00Task *actor)
{
    if (actor->sound) {
        if (actor->sound->finished) {
            delete_task(&actor->sound->task);
            actor->sound = 0;
        } else {
            position_effect(actor->sound, &stagelast_set00_position);
        }
    } else if (actor->sound_timer-- <= 0) {
        int code;
        float r;
        actor->sound_timer = 7.0F * GAME_TICKS_PER_SECOND -
                             stagelast_phase * (0.7F * GAME_TICKS_PER_SECOND);
        r = rand() / RAND_RANGE;
        switch (stagelast_phase) {
        case FINAL_START:
            code = r < 0.7F ? 0x170001 : 0x170000;
            break;
        case FINAL_FIRST_TARGET:
            code = r < 0.3F ? 0x170001 : 0x170000;
            break;
        case FINAL_SECOND_TARGET:
            code = r < 0.5F ? 0x170000 : 0x170003;
            break;
        case FINAL_PREPARE_CONTACT:
            code = r < 0.7F ? 0x170003 : 0x170005;
            break;
        default:
            code = r < 0.3F ? 0x170003 : 0x170005;
            break;
        }
        actor->sound =
            play_enemy_sound(&actor->task, &stagelast_set00_position, code);
    }
}
