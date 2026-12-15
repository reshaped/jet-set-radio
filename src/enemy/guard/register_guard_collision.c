#include "collision/body_model.h"
#include "collision/motion_call.h"
#include "draw/matrix.h"
#include "enemy/squad/guard_command.h"

extern JointPoints *guard_joint_targets;

/* JOINT_POINT(i) is guard_joint_targets[i].dst. CodeWarrior's arm builds
 * the original's code. it steps MOTION_KEY's (i << 1) + i pointer widths from
 * the first dst. a JointPoints is three pointer widths on the SH-4 */
#ifdef __MWERKS__
#define JOINT_POINT(i)                                                         \
    (*MOTION_KEY(Vec3 *, &guard_joint_targets->dst, i, sizeof(void *)))
#else
#define JOINT_POINT(i) (guard_joint_targets[i].dst)
#endif

/* the member queues a GuardCommand within this distance of the skater.
 * update_enemy_member stores the member's distance from the skater in
 * point.distance */
#define GUARD_COMMAND_RANGE 500.0F

/* the member's register_collision callback. while first or second is set,
 * it registers member.extra at JOINT_POINT(action_data[0]). the attack
 * motions set all three */
#pragma opt_common_subs off
void register_guard_collision(Task *task)
{
    if (GUARD(task)->first || GUARD(task)->second) {
        int entry;

        motion_points(GUARD(task)->member.model, GUARD(task)->member.motion,
                      0.0F, &guard_joint_targets);
        njPushMatrixEx();
        njUnitMatrix(0);
        entry = GUARD(task)->member.action_data[0];
        njTranslateEx(JOINT_POINT(entry));
        REGISTER_MOTION(body_call, GUARD(task)->member.extra, 0, 0.0F,
                        &GUARD(task)->extra_hits, GUARD(task)->member.task.id);
        njPopMatrixEx();
    } else {
        refresh_body_position(GUARD(task)->member.extra);
    }
    register_member_collision(&GUARD(task)->member.task);
    if (GUARD(task)->member.point.distance < GUARD_COMMAND_RANGE) {
        create_command(&GUARD(task)->member.task, draw_guard_command,
                       init_guard_command, destroy_guard_command,
                       sizeof(GuardCommand));
    }
}
