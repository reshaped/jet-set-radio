#include "enemy/enemy_movement.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/squad/pack.h"

/* pack_member_begin_jump, pack_member_launch and pack_member_resume hold
 * vertical_speed at this. above 0, it keeps resolve_member_ground from
 * skipping the ground under a dog with no speed */
#define GROUND_PROBE_SPEED 0.01F

#pragma opt_common_subs off
void pack_member_begin_jump(Task *task)
{
    EnemyMember *v = MEMBER(task);
    if (v->frame == v->base->frames - 1) {
        if (v->point.flags & ENEMY_PLAYER_CONTACT) {
            v->state = DOG_LAUNCH;
            v->animation = DOG_ANIM_AIRBORNE;
        } else {
            v->state = DOG_RESUME;
            v->animation = DOG_ANIM_LAND;
            v->point.flags &= ~ENEMY_ATTACK_REQUEST;
        }
    }
    v->vertical_speed = GROUND_PROBE_SPEED;
    v->point.rotation.y = v->saved_yaw;
}

void pack_member_launch(Task *task)
{
    EnemyMember *v = MEMBER(task);
    if (v->point.flags & ENEMY_ATTACK_PENDING) {
        v->state = DOG_RESUME;
        v->animation = DOG_ANIM_LAND;
    }
    v->vertical_speed = GROUND_PROBE_SPEED;
}

void pack_member_resume(Task *task)
{
    EnemyMember *v = MEMBER(task);
    v->point.flags &= ~(MEMBER_RECOVERING | MEMBER_ATTACHED);
    if (v->frame == v->base->frames - 1) {
        v->state = MEMBER_APPROACH;
        v->animation = DOG_ANIM_MOVE;
        v->action_timer = 0;
    }
    v->vertical_speed = GROUND_PROBE_SPEED;
}

static inline void update_pack_jump(Task *task, int animation)
{
    EnemyMember *v = MEMBER(task);
    v->next_position.y += v->vertical_speed;
    if (v->animation == DOG_ANIM_BEGIN_ACTION ||
        v->animation == DOG_ANIM_SELECT_ACTION) {
        v->animation = animation;
    }
    if (!(v->point.flags & ENEMY_AIRBORNE)) {
        v->state = DOG_BEGIN_JUMP;
        v->point.rotation.x = 0;
        v->animation = DOG_ANIM_TAKEOFF;
        v->point.speed = 0;
        v->point.flags &= ~ENEMY_PLAYER_CONTACT;
    }
    v->point.rotation.y = v->saved_yaw;
}

void pack_member_jump_a(Task *task)
{
    update_pack_jump(task, DOG_ANIM_ACTION_LAND);
}

void pack_member_jump_b(Task *task)
{
    update_pack_jump(task, DOG_ANIM_ACTION_END);
}

void move_pack_member(Task *task)
{
    EnemyMember *v = MEMBER(task);
    Angles rotation;
    int i = PACK(task)->pace_index;
    /* PackMember.pace_points[i], addressed through its byte offset */
    Vec3 delta = *(Vec3 *)((char *)PACK(task)->pace_points +
                           ((i << 1) + (unsigned)i) * sizeof(float));

    njSubVector(&delta, &v->point.position);
    delta.y = 0;
    njMemCopy(&rotation, &v->point.rotation, sizeof(Angles));
    aim_toward_vector(&rotation, &delta, PACE_TURN_STEP);
    if (game_sqrt(delta.x * delta.x + delta.z * delta.z) <=
        v->group->movement->min_step) {
        PACK(task)->pace_index = 1 - PACK(task)->pace_index;
    }
    angles_to_vector(&rotation, &delta);
    v->next_position.x += delta.x * v->point.speed;
    v->next_position.y += v->vertical_speed;
    v->next_position.z += delta.z * v->point.speed;
    PACK(task)->angle = step_angle(
        PACK(task)->angle,
        signed_angle_difference(rotation.y, v->group->enemy->rotation.y),
        PACE_ANGLE_STEP);
    if (PACK(task)->angle > ANGLE_QUARTER_TURN) {
        PACK(task)->angle = ANGLE_QUARTER_TURN;
    } else if (PACK(task)->angle < -ANGLE_QUARTER_TURN) {
        PACK(task)->angle = -ANGLE_QUARTER_TURN;
    }
}
