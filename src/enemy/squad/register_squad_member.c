#include "collision/body_model.h"
#include "enemy/squad/squad_member.h"
#include "collision/motion_call.h"

void register_squad_member(SquadMember *member)
{
    if ((member->point.flags & FORMATION_SIGNAL) &&
        (member->point.flags & MEMBER_CAN_ATTACK)) {
        REGISTER_MOTION(body_call, member->alt_body, member->pose, 0.0F,
                        &member->body_hits, member->task.id);
        refresh_body_position(member->body);
    } else {
        REGISTER_MOTION(body_call, member->body, member->pose, 0.0F,
                        &member->body_hits, member->task.id);
        refresh_body_position(member->alt_body);
    }
}
