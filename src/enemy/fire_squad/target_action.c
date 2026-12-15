#include "enemy/fire_squad/fire_squad.h"
#include "enemy/enemy_groups.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "enemy/fire_squad/trail.h"
#include "enemy/squad/member_setup.h"
#include "system/member_offset.h"

#pragma opt_propagation off
#pragma opt_common_subs off
void fire_squad_member_choose_target(Task *task)
{
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    Vec3 delta;
    Angles aim = fire_squad_target_angles;
    Vec3 target;
    MEMBER(task)->state = FIRE_END_TURN;
    MEMBER(task)->animation = FIRE_ANIM_WINDUP;
    if (fire->trail) {
        delete_task(&fire->trail->task);
    }
    fire->trail = 0;
    if (!fire->sequence) {
        fire->target = rand() / RAND_RANGE * 3;
    } else {
        signed char *index = &fire->target;
        if (++*index >= FIRE_SQUAD_TARGETS) {
            fire->target = 0;
        }
    }

#ifdef __MWERKS__
    /* the same store as the other arm, with each field's offset in a
     * variable of its own. CodeWarrior then loads the two offsets
     * separately, as the original does */
    {
        unsigned duration = MEMBER_OFFSET(FireSquadMember, source.duration);
        unsigned index = MEMBER_OFFSET(FireSquadMember, target);
        *(int *)((char *)fire + duration) =
            fire_squad_targets[*(signed char *)((char *)fire + index)].duration;
    }
#else
    fire->source.duration = fire_squad_targets[fire->target].duration;
#endif
    ++fire->sequence;
    njPushMatrixEx();
    njTranslateEx(&MEMBER(task)->point.position);
    rotate_y(MEMBER(task)->point.rotation.y + ANGLE_HALF_TURN);
    transform_point(&fire_squad_targets[fire->target].position, &target);
    njPopMatrixEx();
    delta.x = target.x - MEMBER(task)->point.position.x;
    delta.y = target.y - (MEMBER(task)->point.position.y + FIRE_AIM_HEIGHT);
    delta.z = target.z - MEMBER(task)->point.position.z;
    aim_toward_vector(&aim, &delta, ANGLE_HALF_TURN);
    fire->pitch = aim.x;
    fire->target_yaw =
        signed_angle_difference(aim.y, MEMBER(task)->point.rotation.y);
    fire->yaw = 0;
}
