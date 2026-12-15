#include "timing.h"
#include "enemy/enemy_resources.h"
#include "motion/angles.h"
#include "enemy/helicopter/helicopter.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "enemy/helicopter/effect.h"
#include "draw/material.h"
#include "sound/effect_ids.h"
#include "stages/group.h"
#include "stages/draw.h"
#include "collision/body_model.h"
#include "collision/contact.h"
#include "enemy/enemy_impact.h"
#include "system/member_offset.h"

void init_helicopter_effect(Task *task, void *variant);
void destroy_helicopter_effect(Task *task);
void update_helicopter_effect(Task *task);
void draw_helicopter_effect(Task *task);

/* the swing's radius at launch. steer_helicopter_effect shrinks it a
 * percent a tick */
#define SWING_RADIUS 10

/* &(e)->trail[i], spelled in bytes */
#define TRAIL(e, i)                                                            \
    ((Vec3 *)((char *)(e) + (((i) << 1) + (unsigned)(i)) * 4 +                 \
              MEMBER_OFFSET(HelicopterEffect, trail)))

#pragma opt_common_subs off
#pragma opt_propagation off

void create_helicopter_effect(Helicopter *v, Vec3 *origin, Vec3 *target,
                              int variant)
{
    Vec3 position;
    HelicopterEffect *e = (HelicopterEffect *)create_task_with_arg(
        &v->task, update_helicopter_effect, draw_helicopter_effect,
        init_helicopter_effect, destroy_helicopter_effect,
        sizeof(HelicopterEffect), allocate_effect_id(), (void *)variant, 0);

    position = *origin;
    e->origin = position;
    e->position = position;
    e->target = *target;
}

#define EFFECT(t) ((HelicopterEffect *)(t))

#define SET_EFFECT(N)                                                          \
    EFFECT(task)->model = N##_detail_model;                                    \
    EFFECT(task)->textures = N##_detail_texture;                               \
    EFFECT(task)->motion = N##_detail_motion;                                  \
    EFFECT(task)->flash = N##_extra_models[0];                                 \
    EFFECT(task)->ring = N##_extra_model_1;                                    \
    EFFECT(task)->flash_textures = N##_flash_textures;                         \
    EFFECT(task)->flash_motion = N##_extra_pair_motions[0];                    \
    EFFECT(task)->ring_motion = N##_extra_pair_motion_1;                       \
    EFFECT(task)->ring_textures = N##_extra_textures[0]

void init_helicopter_effect(Task *task, void *variant)
{
    EFFECT(task)->state = HELICOPTER_EFFECT_START;
    EFFECT(task)->flags = 0;
    EFFECT(task)->timer = 0;
    EFFECT(task)->sound = 0;
    EFFECT(task)->segment = create_segment(EFFECT(task)->task.id);
    EFFECT(task)->segment->tag = 63;
    EFFECT(task)->body = create_body(16, 8, 0, &helicopter_detail_collision);
    if (!variant) {
        SET_EFFECT(helicopter);
        EFFECT(task)->type = IMPACT_HELICOPTER;
    } else {
        SET_EFFECT(alternate_helicopter);
        EFFECT(task)->type = IMPACT_HEAVY_HELICOPTER;
    }
}

void destroy_helicopter_effect(Task *task)
{
    free_segment(EFFECT(task)->segment);
    free_body(EFFECT(task)->body);
    free_effect_id(EFFECT(task)->task.id);
}

void update_helicopter_effect(Task *task)
{
    if (EFFECT(task)->sound) {
        if (EFFECT(task)->sound->finished) {
            delete_task(&EFFECT(task)->sound->task);
            EFFECT(task)->sound = 0;
        } else {
            position_effect(EFFECT(task)->sound, &EFFECT(task)->position);
        }
    }
    helicopter_effect_steps[EFFECT(task)->state](&EFFECT(task)->task);
#ifdef NONMATCHING
    /* @bug start_helicopter_effect deletes a shot whose target is its
     * position, before it fills the trail. the original goes on, and
     * registers the deleted shot's body */
    if (task->flags & TASK_DELETE) {
        return;
    }
#endif
    if (EFFECT(task)->flags & HELICOPTER_EFFECT_RING) {
        animate_helicopter_effect(EFFECT(task));
    }
    njPushMatrixEx();
    njTranslateEx(&EFFECT(task)->position);
    rotate_y(EFFECT(task)->rotation.y);
    {
        unsigned mask = HELICOPTER_EFFECT_BODY_VISIBLE;
        if (EFFECT(task)->flags & mask) {
            rotate_x(-EFFECT(task)->rotation.x);
        }
    }
    EFFECT(task)->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(EFFECT(task)->task.matrix));
    if (EFFECT(task)->alternate &&
        (EFFECT(task)->flags & HELICOPTER_EFFECT_BODY_VISIBLE)) {
        advance_helicopter_trail(EFFECT(task));
        transform_point(&helicopter_trail_offset,
                        TRAIL(EFFECT(task), EFFECT(task)->index));
    }
    EFFECT(task)->alternate = ~EFFECT(task)->alternate;
    register_helicopter_effect(EFFECT(task));
    njPopMatrixEx();
}

void draw_helicopter_effect(Task *task)
{
    NinjaMaterial color = helicopter_effect_material;

    if (EFFECT(task)->flags & HELICOPTER_EFFECT_BODY_VISIBLE) {
        njControl3D(0);
        njSetTexture(EFFECT(task)->textures);
        draw_motion(EFFECT(task)->model, EFFECT(task)->motion,
                    EFFECT(task)->frame, MESH_TOON);
    }
    if (EFFECT(task)->flags & HELICOPTER_EFFECT_RING) {
        njPopMatrixEx();
        njPushMatrixEx();
        njTranslateEx(&EFFECT(task)->origin);
        rotate_y(EFFECT(task)->rotation.y);
        rotate_x(-EFFECT(task)->rotation.x);
        if (EFFECT(task)->flags & HELICOPTER_EFFECT_FLASH) {
            njControl3D(0);
            njSetTexture(EFFECT(task)->flash_textures);
            draw_motion(EFFECT(task)->flash, EFFECT(task)->flash_motion,
                        EFFECT(task)->flash_frame, MESH_EASY);
        }
        if (EFFECT(task)->alpha != 0) {
            njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
            njSetConstantAttr(-1, NJD_FST_UA);
            color.alpha = EFFECT(task)->alpha;
            set_constant_material(&color);
        } else {
            njControl3D(NJD_CONTROL_3D_SHADOW);
        }
        draw_motion(EFFECT(task)->ring, EFFECT(task)->ring_motion,
                    EFFECT(task)->ring_frame, MESH_TOON);
        njPopMatrixEx();
        njPushMatrixEx();
    }
    if (EFFECT(task)->flags & HELICOPTER_EFFECT_TRAIL) {
        draw_helicopter_trail(EFFECT(task));
    }
}

#ifndef JGR_PAL50
#pragma opt_propagation on
#endif
#pragma opt_common_subs on

void start_helicopter_effect(Task *task)
{
    HelicopterEffect *e = (HelicopterEffect *)task;
    Vec3 delta = e->target;
    Vec3 point;
    unsigned i;
#if defined(__MWERKS__) && defined(JGR_PAL50)
    unsigned limit, offset, tail_offset;
#endif

    njSubVector(&delta, &e->position);
    if (delta.x == 0 && delta.y == 0 && delta.z == 0) {
        delete_task(task);
        return;
    }
    e->direction = delta;
    njUnitVector(&e->direction);
    aim_toward_vector(&e->rotation, &delta, ANGLE_HALF_TURN);
    e->state = HELICOPTER_EFFECT_FLIGHT;
    e->flags |= HELICOPTER_EFFECT_BODY_VISIBLE | HELICOPTER_EFFECT_FLASH |
                HELICOPTER_EFFECT_RING | HELICOPTER_EFFECT_TRAIL;
    e->alpha = e->frame = e->flash_frame = e->ring_frame = 0;
    e->index = 0;
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&e->position);
    rotate_y(e->rotation.y);
    rotate_x(-e->rotation.x);
    transform_point(&helicopter_trail_offset, &point);
    njPopMatrixEx();
#if defined(__MWERKS__) && defined(JGR_PAL50)
    /* this arm builds the original's code under JGR_PAL50. it fills
     * trail's 25 entries two at a time, and then the last one alone, by byte
     * offsets */
    i = 0;
    limit = HELICOPTER_TRAIL_SAMPLES - 2;
    offset = 0;
    do {
        Vec3 *trail = (Vec3 *)((char *)e->trail + offset);
        trail[0] = point;
        trail[1] = point;
        offset += 2 * sizeof(Vec3);
        i += 2;
    } while (i < limit);
    goto init_tail;
    do {
        *(Vec3 *)((char *)e->trail + tail_offset) = point;
        tail_offset += sizeof(Vec3);
        ++i;
    check_tail:;
    } while (i < HELICOPTER_TRAIL_SAMPLES);
#else
    for (i = 0; i < HELICOPTER_TRAIL_SAMPLES; ++i) {
        e->trail[i] = point;
    }
#endif
    e->alternate = 0;
    e->phase = ANGLE_FULL_TURN;
    e->radius = SWING_RADIUS;
    e->center = e->position;
    e->scroll = 0;
#if defined(__MWERKS__) && defined(JGR_PAL50)
    return;
init_tail:
    tail_offset = i << 1;
    tail_offset += i;
    tail_offset *= sizeof(float);
    goto check_tail;
#endif
}
