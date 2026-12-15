#ifndef JGR_MEMBER_ASSETS_H
#define JGR_MEMBER_ASSETS_H

#include "enemy/enemy_resources.h"
#include "runtime.h"
#include "enemy/squad/member_setup.h"
#include "archives/relocate.h"
#include "motion/allocate.h"

enum RiotAction { RIOT_BEGIN_EFFECT = 4, RIOT_UPDATE_EFFECT = 5 };

enum RiotAnimation {
    RIOT_ANIM_ENTER = 20,
    RIOT_ANIM_ACTIVE = 21,
    RIOT_ANIM_RECOVER = 22
};

extern TaskCallback riot_police_actions[], riot_police_wide_actions[],
    riot_police_motion_steps[];
extern TaskCallback killer_actions[], killer_motion_steps[];

/* the wide riot member's targets. while its effect_motion plays,
 * draw_enemy_member places two points on joint 9. they are the effect model's
 * origin and the point it faces away from */
extern JointPoints *riot_police_joint_targets;

#endif
