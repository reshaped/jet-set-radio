#include "enemy/enemy_tracking.h"
#include "enemy/fire_squad/fire_squad.h"
#include "stages/stage_targets.h"
#include "system/member_offset.h"

#pragma opt_propagation off
#pragma opt_common_subs off
#define OWNER(m) ((m)->group->enemy)
#define TARGET(m) (OWNER(m)->group_target)

void register_fire_squad_member_collision(Task *task)
{
    TargetState *target;
    unsigned type;
    if (MEMBER(task)->state == FIRE_TRACK_TARGET) {
        apply_fire_squad_member_pitch(task);
    } else if (MEMBER(task)->state == FIRE_END_TURN) {
        apply_fire_squad_member_pitch(task);
        apply_fire_squad_member_yaw(task);
    } else if (MEMBER(task)->state == FIRE_RECOVER) {
        apply_fire_squad_member_yaw(task);
    }
    fire_squad_joint_targets->dst = FIRE_SQUAD_MEMBER(task)->points;
    motion_points(MEMBER(task)->model, MEMBER(task)->motion, 0,
                  &fire_squad_joint_targets);
    register_member_collision(task);
#ifdef __MWERKS__
    /* the same read as TARGET(MEMBER(task)), with the offset in a variable
     * of its own. CodeWarrior then loads the offset before the owner
     * pointer, as the original does */
    {
        unsigned offset = MEMBER_OFFSET(EnemyTask, group_target);
        EnemyTask *owner = OWNER(MEMBER(task));
        target = *(TargetState **)((char *)owner + offset);
    }
#else
    target = TARGET(MEMBER(task));
#endif
    if (target && !target->completed) {
        transform_target(target);
        update_target_instance(TARGET(MEMBER(task)), 0);
    }
    type = OWNER(MEMBER(task))->type;
    if (type == ENEMY_FLAME_ALT &&
        !(MEMBER(task)->point.flags & ENEMY_HIDDEN)) {
        add_enemy_point(&MEMBER(task)->point.position, type);
    }
}
