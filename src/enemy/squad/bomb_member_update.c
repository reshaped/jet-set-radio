#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "motion/vector.h"
#include "enemy/squad/bomb_member.h"
#include "system/member_offset.h"
#include "effect/pulse.h"
#include "stages/stage_targets.h"

#define OWNER(t) (MEMBER(t)->group->enemy)
#define TARGET(t) (OWNER(t)->group_target)
#define PULSE(t, i) ((Pulse *)BOMB_MEMBER(t)->pulses[i])

#pragma opt_common_subs off
#pragma opt_propagation off
void update_bomb_member(Task *task)
{
    TargetState *target;
    unsigned type;

    if (MEMBER(task)->point.flags & ENEMY_DEPARTED) {
        return;
    }
    if (MEMBER(task)->sound) {
        if (MEMBER(task)->sound->finished) {
            delete_task(&MEMBER(task)->sound->task);
            MEMBER(task)->sound = 0;
        } else {
            position_effect(MEMBER(task)->sound, &MEMBER(task)->point.position);
        }
    }
    MEMBER(task)->point.distance = njDistanceP2P(
        &MEMBER(task)->point.position, &PLAYER_POSITION(MEMBER(task)->group));
    if (MEMBER(task)->point.flags & MEMBER_BRAKE_REQUEST) {
        MEMBER(task)->point.flags &= ~MEMBER_BRAKE_REQUEST;
        if (!(MEMBER(task)->point.flags & ENEMY_ATTACK_PENDING)) {
            MEMBER(task)->state = MEMBER_DECELERATE;
            if (MEMBER(task)->point.speed != 0) {
                MEMBER(task)->animation = MEMBER_ANIM_SLOW;
            } else {
                MEMBER(task)->animation = MEMBER_ANIM_STOP;
            }
        }
    }
    if (MEMBER(task)->animation != BOMB_ANIM_EXTRA) {
        resolve_member_ground(task);
    }
    bomb_actions[MEMBER(task)->state](task);
    animate_enemy_member(task);
    if (MEMBER(task)->animation != MEMBER_ANIM_HOLD_GRAB &&
        MEMBER(task)->animation != BOMB_ANIM_EXTRA) {
        tilt_enemy_member(task);
    }

    njPushMatrixEx();
    njTranslateEx(&MEMBER(task)->point.position);
    rotate_y(MEMBER(task)->point.rotation.y);
    if (MEMBER(task)->animation == MEMBER_ANIM_HOLD_GRAB) {
        rotate_x(-MEMBER(task)->point.rotation.x);
        rotate_z(-MEMBER(task)->point.rotation.z);
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_member_collision(task);
    if (MEMBER(task)->animation != BOMB_ANIM_EXTRA &&
        !(MEMBER(task)->point.flags & ENEMY_HIDDEN)) {
        if (PULSE(task, 0)) {
            motion_points(MEMBER(task)->model, MEMBER(task)->motion, 0,
                          &bomb_joint_targets);
            PULSE(task, 0)->position = *bomb_joint_targets[0].dst;
            PULSE(task, 1)->position = *bomb_joint_targets[1].dst;
        }
        {
            unsigned offset = MEMBER_OFFSET(EnemyTask, group_target);
            EnemyTask *owner = OWNER(task);
            target = *(TargetState **)((char *)owner + offset);
        }
        if (target && !target->completed) {
            transform_target(target);
            update_target_instance(TARGET(task), 0);
        }
        type = OWNER(task)->type;
        if (type == ENEMY_BOMBER_ALT) {
            add_enemy_point(&MEMBER(task)->point.position, type);
        }
        if (!(MEMBER(task)->point.flags & ENEMY_WAIT_PATH)) {
            add_target_contact(&MEMBER(task)->point.position);
        }
    }
    njPopMatrixEx();
}
