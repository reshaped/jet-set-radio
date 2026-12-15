#pragma opt_common_subs off
#pragma opt_propagation off
#include "motion/enemy_view.h"
#include "enemy/enemy_resources.h"
#include "enemy/squad/squad_member.h"
#include "stages/stage_targets.h"

#define MEMBER(task) ((SquadMember *)(task))
#define TARGET(task) (MEMBER(task)->group->owner->group_target)

void draw_squad_member(Task *task)
{
    Vec3 *direction;
    int mode;
    Model *model;
    SquadMovement *movement;
    EnemyTask *owner;
    int detail;

    if (MEMBER(task)->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    movement = MEMBER(task)->group->movement;
    detail =
        set_enemy_detail_fade(MEMBER(task)->point.bounds, movement->near_range,
                              movement->middle_range, movement->far_range);
    if (!detail) {
        MEMBER(task)->point.flags |= FORMATION_CULLED;
        return;
    }

    MEMBER(task)->point.flags &= ~FORMATION_CULLED;
    if (detail == ENEMY_FULL_DETAIL) {
        model = MEMBER(task)->model;
        mode = MESH_TOON;
    } else if (detail == ENEMY_LOW_DETAIL) {
        model = MEMBER(task)->far_model;
        mode = MESH_TOON;
    } else {
        model = MEMBER(task)->far_model;
        mode = MESH_EASY;
    }

    owner = MEMBER(task)->group->owner;
    if ((owner->flags & ENEMY_TARGET_COMPLETE) ||
        ((MEMBER(task)->point.flags & STANCE_DRAW_TARGET) &&
         draw_target_effect(owner->group_target, &owner->target_frame))) {
        njSetTexture(MEMBER(task)->group->owner->target_textures);
        draw_motion(TARGET(task)->model, MEMBER(task)->pose, 0.0F, MESH_SIMPLE);
    }
    njSetTexture(MEMBER(task)->texture);
    motion_render_points(model, MEMBER(task)->pose, 0.0F, mode,
                         &squad_joint_points);
    if (MEMBER(task)->part_motion) {
        njSetTexture(rocket_part_texture);
        direction = squad_joint_points[0].dst;
        draw_directed_motion(MEMBER(task)->part_model,
                             MEMBER(task)->part_motion, direction,
                             MEMBER(task)->part_frame);
    }
    if (MEMBER(task)->effect_motion) {
        njSetTexture(enemy_shared_texture);
        direction = squad_joint_points[1].dst;
        draw_directed_motion(MEMBER(task)->effect_model,
                             MEMBER(task)->effect_motion, direction,
                             MEMBER(task)->effect_frame);
    }
}
