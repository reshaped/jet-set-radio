#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/squad/squad_member.h"

void aim_squad_member(SquadMember *member, Vec3 *point)
{
    Vec3 delta;

    member->previous_yaw = member->point.rotation.y;
    delta = *point;
    njSubVector(&delta, &member->point.position);
    aim_toward_vector(&member->point.rotation, &delta,
                      member->group->movement->turn_step);
    member->point.rotation.z = 0;
    member->point.rotation.x = 0;
    njMemCopy(&member->target_rotation, &member->point.rotation,
              sizeof(Angles));
}

#pragma opt_common_subs off
int turn_squad_member(SquadMember *member)
{
    member->point.rotation.y =
        step_angle(member->point.rotation.y, member->group->owner->rotation.y,
                   member->group->movement->turn_step);
    member->target_rotation.y = member->point.rotation.y;
    return !signed_angle_difference(member->point.rotation.y,
                                    member->group->owner->rotation.y);
}

#pragma opt_common_subs on
void begin_squad_action(SquadMember *member)
{
    member->action_timer = member->controller->action->initial_ticks;
    member->repeats = member->controller->action->repeat_count;
    member->shot = ENEMY_FIRST_SHOT;
    member->point.flags &= ~(ENEMY_AIM_PENDING | ENEMY_AIM_STARTED);
}
