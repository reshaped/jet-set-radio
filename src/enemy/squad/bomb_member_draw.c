#include "motion/enemy_view.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "draw/ninja_state.h"
#include "enemy/squad/bomb_member.h"
#include "motion/shadow.h"
#include "stages/stage_targets.h"

#define OWNER(t) (MEMBER(t)->group->enemy)
#define TARGET(t) (OWNER(t)->group_target)

#pragma opt_common_subs off
#pragma opt_propagation off
void draw_bomb_member(Task *task)
{
    int detail;
    EnemyTask *owner;

    if (MEMBER(task)->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    detail = set_enemy_detail_fade(
        MEMBER(task)->point.bounds, bomb_movement.near_range,
        bomb_movement.middle_range, bomb_movement.far_range);
    if (detail == ENEMY_CULLED) {
        MEMBER(task)->point.flags |= MEMBER_CULLED;
        return;
    }
    MEMBER(task)->point.flags &= ~MEMBER_CULLED;
    if (MEMBER(task)->animation != BOMB_ANIM_EXTRA) {
        njSetTexture(MEMBER(task)->textures);
        if (detail == ENEMY_FULL_DETAIL) {
            draw_motion(MEMBER(task)->model, MEMBER(task)->motion, 0,
                        MESH_TOON);
            set_mesh_rotation(enemy_shadow_angle -
                              MEMBER(task)->point.rotation.y);
            draw_motion(MEMBER(task)->shadow, MEMBER(task)->motion, 0,
                        MESH_ROTATED);
        } else if (detail == ENEMY_LOW_DETAIL) {
            draw_motion(MEMBER(task)->alternate_model, MEMBER(task)->motion, 0,
                        MESH_TOON);
            set_mesh_rotation(enemy_shadow_angle -
                              MEMBER(task)->point.rotation.y);
            draw_motion(MEMBER(task)->shadow, MEMBER(task)->motion, 0,
                        MESH_ROTATED);
        } else {
            draw_motion(MEMBER(task)->alternate_model, MEMBER(task)->motion, 0,
                        MESH_EASY);
        }
    } else if (BOMB_MEMBER(task)->extra_motion) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(MEMBER(task)->textures);
        draw_motion(bomb_extra_model, BOMB_MEMBER(task)->extra_motion,
                    BOMB_MEMBER(task)->extra_frame, MESH_TOON);
    }
    owner = OWNER(task);
    if (draw_target_effect(owner->group_target, &owner->target_frame)) {
        njSetTexture(OWNER(task)->target_textures);
        draw_motion(TARGET(task)->model, MEMBER(task)->motion, 0, MESH_SIMPLE);
    }
}
