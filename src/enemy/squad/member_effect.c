#include "enemy/squad/enemy_squads.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "draw/ninja_state.h"
#include "enemy/squad/member_effect.h"
#include "draw/material.h"
#include "task/stage.h"
#include "motion/mesh.h"

void init_member_effect(Task *task);
void destroy_member_effect(Task *task);
void update_member_effect(Task *task);
void draw_member_effect(Task *task);

void create_member_effect(Task *task, Vec3 *position, unsigned aim)
{
    int id = allocate_effect_id();
    MemberEffect *e = EFFECT(create_task(
        task, update_member_effect, draw_member_effect, init_member_effect,
        destroy_member_effect, sizeof(MemberEffect), id, 0));
    e->position = *position;
    e->aim = aim;
}

void init_member_effect(Task *task)
{
    NinjaMaterial initial = member_effect_initial_color;
    unsigned i;

    EFFECT(task)->state = MEMBER_EFFECT_TARGET;
    EFFECT(task)->color = initial;
    EFFECT(task)->motion = 0;
    EFFECT(task)->overlay = 0;
    i = rand() / RAND_RANGE + 0.5F;
    switch (stage_group()) {
    case STAGE_SHIBUYA:
    default:
        EFFECT(task)->model = riot_police_part_models[i];
        EFFECT(task)->overlay_model = riot_police_model_pair_b[i];
        break;
    case STAGE_BENTEN:
        EFFECT(task)->model = riot_police_model_pair_c[i];
        EFFECT(task)->overlay_model = riot_police_model_pair_d[i];
        break;
    }
    EFFECT(task)->flags = ENEMY_HIDDEN;
    EFFECT(task)->sound = 0;
    EFFECT(task)->segment = create_segment(task->id);
    EFFECT(task)->body = create_body(8, 1, 0, riot_police_nodes[i]);
}

void destroy_member_effect(Task *task)
{
    free_segment(EFFECT(task)->segment);
    free_body(EFFECT(task)->body);
    free_effect_id(task->id);
}

void update_member_effect(Task *task)
{
    if (EFFECT(task)->sound) {
        if (EFFECT(task)->sound->finished) {
            delete_task(&EFFECT(task)->sound->task);
            EFFECT(task)->sound = 0;
        } else {
            position_effect(EFFECT(task)->sound, &EFFECT(task)->position);
        }
    }
    member_effect_states[EFFECT(task)->state](task);
    if (!(EFFECT(task)->flags & ENEMY_HIDDEN)) {
        njPushMatrixEx();
        njTranslateEx(&EFFECT(task)->position);
        rotate_y(enemy_shadow_angle);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        if (EFFECT(task)->state == MEMBER_EFFECT_ADVANCE) {
            register_member_effect(task);
        }
        njPopMatrixEx();
    }
}

void draw_member_effect(Task *task)
{
    float depth;

    if (EFFECT(task)->flags & ENEMY_HIDDEN) {
        return;
    }
    if (sphere_depth_visible(&riot_police_bounds.center,
                             riot_police_bounds.radius, 500, &depth)) {
        if (EFFECT(task)->motion) {
            njControl3D(NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
            njSetConstantAttr(~0, NJD_FST_UA);
            draw_motion(EFFECT(task)->model, EFFECT(task)->motion,
                        EFFECT(task)->frame, MESH_EASY);
        }
        if (EFFECT(task)->overlay) {
            njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
            njSetConstantAttr(~0, NJD_FST_UA);
            set_constant_material(&EFFECT(task)->color);
            draw_motion(EFFECT(task)->overlay_model, EFFECT(task)->overlay,
                        EFFECT(task)->overlay_frame, MESH_EASY);
        }
    }
}

void start_member_effect_targeting(Task *task)
{
    EFFECT(task)->state = MEMBER_EFFECT_ARC;
    switch (EFFECT(task)->aim) {
    case MEMBER_AIM_DIRECT:
        target_member_effect(task);
        break;
    case MEMBER_AIM_OFFSET:
        offset_member_effect(task);
        break;
    case MEMBER_AIM_LEAD:
        lead_member_effect(task);
        break;
    }
    EFFECT(task)->arc_ticks = 0;
}
