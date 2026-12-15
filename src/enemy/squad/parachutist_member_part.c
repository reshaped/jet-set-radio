#include "enemy/enemy_groups.h"
#include "enemy/enemy_resources.h"
#include "motion/enemy_view.h"
#include "enemy/squad/parachutist_member.h"
#include "enemy/squad/member_setup.h"
#include "motion/allocate.h"
#include "motion/bake.h"
#include "task/pool.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    unsigned flags;
    BoundingSphere *bounds;
    Model *model;
    TextureList *textures;
    Motion *motion, *pose;
    float frame;
    EnemyMember *owner;
} ParachutistPart;

#define PART(t) ((ParachutistPart *)(t))

void init_parachutist_member_part(Task *);
void destroy_parachutist_member_part(Task *);
void update_parachutist_member_part(Task *);
void draw_parachutist_member_part(Task *);

#pragma opt_common_subs off
void create_parachutist_member_part(Task *task)
{
    ParachutistPart *part = PART(create_task(
        task, update_parachutist_member_part, draw_parachutist_member_part,
        init_parachutist_member_part, destroy_parachutist_member_part,
        sizeof(ParachutistPart), allocate_effect_id(), 0));
    part->owner = MEMBER(task);
}

void init_parachutist_member_part(Task *task)
{
    PART(task)->model = parachutist_part_models[0];
    PART(task)->motion = parachutist_part_motion;
    PART(task)->textures = parachutist_texture;
    PART(task)->frame = 0;
    PART(task)->bounds = &parachutist_part_bounds[0];
    PART(task)->pose =
        allocate_motion(PART(task)->model, parachutist_part_motion, 1);
}

void destroy_parachutist_member_part(Task *task)
{
    syFree(PART(task)->pose);
    free_effect_id(task->id);
}

void update_parachutist_member_part(Task *task)
{
    if (PART(task)->flags & ENEMY_DEPARTED) {
        return;
    }
    parachutist_part_states[PART(task)->state](task);
    njPushMatrixEx();
    njTranslateEx(&PART(task)->position);
    rotate_y(PART(task)->rotation.y);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
}

void draw_parachutist_member_part(Task *task)
{
    int detail;

    if (PART(task)->owner->point.flags &
        (ENEMY_WAIT_PATH | ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    detail = set_enemy_fade(PART(task)->bounds, parachutist_movement.near_range,
                            parachutist_movement.far_range);
    if (!detail) {
#ifdef NONMATCHING
        if (port_is_midpoint()) {
            return;
        }
#endif
        if (PART(task)->state == PARA_PART_HOLD) {
            PART(task)->flags |= ENEMY_DEPARTED;
            delete_task(task);
        }
        return;
    }
#ifdef NONMATCHING
    Model *previous = PART(task)->model;
#endif
    if (detail == ENEMY_FULL_DETAIL) {
        if (PART(task)->state == PARA_PART_ATTACH) {
            PART(task)->model = parachutist_part_models[0];
        } else {
            PART(task)->model = parachutist_extra_models[0];
        }
    } else {
        if (PART(task)->state == PARA_PART_ATTACH) {
            PART(task)->model = parachutist_part_model_alt;
        } else {
            PART(task)->model = parachutist_extra_model_alt;
        }
    }
    njSetTexture(PART(task)->textures);
    draw_motion(PART(task)->model, PART(task)->motion, PART(task)->frame,
                MESH_TOON);
#ifdef NONMATCHING
    if (port_is_midpoint()) {
        PART(task)->model = previous;
    }
#endif
}

void follow_parachutist_member(Task *task)
{
    PART(task)->position = PART(task)->owner->point.position;
    njMemCopy(&PART(task)->rotation, &PART(task)->owner->point.rotation,
              sizeof(Angles));
}

void parachutist_member_part_start(Task *task)
{
    follow_parachutist_member(task);
    PART(task)->motion = parachutist_part_motion;
    PART(task)->frame = 0;
    PART(task)->state = PARA_PART_ATTACH;
}

void parachutist_member_part_attach(Task *task)
{
    EnemyMember *owner;

    follow_parachutist_member(task);
    owner = PART(task)->owner;
    if (owner->state == PARA_DECELERATE) {
        PART(task)->motion = parachutist_extra_motion;
        PART(task)->frame = 0;
        PART(task)->state = PARA_PART_ADVANCE;
        PART(task)->bounds = &parachutist_part_bounds[1];
    } else {
        bake_layers(PART(task)->model, PART(task)->pose, 0, owner->motion, 0,
                    parachutist_part_motion, 0);
        PART(task)->motion = PART(task)->pose;
    }
}

void parachutist_member_part_advance(Task *task)
{
    if (advance_motion(PART(task)->motion, &PART(task)->frame, 1,
                       MOTION_CLAMP)) {
        PART(task)->state = PARA_PART_HOLD;
    }
    if (PART(task)->frame < PARA_PART_RELEASE_FRAME) {
        follow_parachutist_member(task);
    }
}

void parachutist_member_part_hold(Task *task)
{
}
