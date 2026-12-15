#pragma opt_common_subs off
#include "enemy/enemy_movement.h"
#include "enemy/enemy_resources.h"
#include "enemy/squad/squad_member.h"
#include "collision/body_model.h"
#include "motion/allocate.h"
#include "sound/effect_ids.h"

#define MEMBER(task) ((SquadMember *)(task))

void init_squad_member(Task *task, void *arg)
{
    MEMBER(task)->texture = rocket_texture;
    if ((unsigned)arg == ENEMY_ROCKET) {
        MEMBER(task)->model = rocket_model_a;
        MEMBER(task)->far_model = rocket_model_b;
        MEMBER(task)->part_model = rocket_part_model_a;
    } else {
        MEMBER(task)->model = rocket_model_c;
        MEMBER(task)->far_model = rocket_model_d;
        MEMBER(task)->part_model = rocket_part_model_b;
    }
    MEMBER(task)->point.bounds = &squad_member_bounds;
    MEMBER(task)->animation = MEMBER(task)->previous_animation =
        STANCE_ANIM_IDLE;
    MEMBER(task)->animation_started = 0;
    MEMBER(task)->blend = 0.0F;
    MEMBER(task)->frame = 0.0F;
    MEMBER(task)->overlay_frame = 0.0F;
    MEMBER(task)->unused_frame = 0.0F;
    MEMBER(task)->state = STANCE_START;
    MEMBER(task)->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    MEMBER(task)->shadow = enemy_shared_shadow;
    MEMBER(task)->effect_model = enemy_shared_model_b;
    MEMBER(task)->effect_motion = 0;
    MEMBER(task)->pose =
        allocate_motion(MEMBER(task)->model, rocket_motions[0], 1);
    MEMBER(task)->previous_pose =
        allocate_motion(MEMBER(task)->model, rocket_motions[0], 1);
    MEMBER(task)->segment = create_segment(task->id);
    MEMBER(task)->body = create_body(4, 1, 0, &enemy_capsule_model);
    MEMBER(task)->alt_body = create_body(4, 1, 0, &enemy_alt_capsule_model);
}

void destroy_squad_member(Task *task)
{
    syFree(MEMBER(task)->pose);
    syFree(MEMBER(task)->previous_pose);
    free_segment(MEMBER(task)->segment);
    free_body(MEMBER(task)->body);
    free_body(MEMBER(task)->alt_body);
    free_effect_id(task->id);
}
