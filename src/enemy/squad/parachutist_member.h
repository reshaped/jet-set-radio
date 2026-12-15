#ifndef JGR_PARACHUTIST_MEMBER_H
#define JGR_PARACHUTIST_MEMBER_H

#include "enemy/squad/enemy_member.h"
#include "enemy/enemy_groups.h"

enum ParaAction {
    PARA_SPAWN_PART = 1,
    PARA_BEGIN_ACTION = 4,
    PARA_TRACK_TARGET = 5,
    PARA_APPROACH = 19,
    PARA_DECELERATE = 20,
    PARA_FINISH_ACTION = 21
};

enum ParaAnimation {
    PARA_ANIM_START = 20,
    PARA_ANIM_APPROACH = 21,
    PARA_ANIM_ACTION = 22,
    PARA_ANIM_EFFECT = 23,
    PARA_ANIM_RECOVER = 24
};

enum ParaPartState {
    PARA_PART_START,
    PARA_PART_ATTACH,
    PARA_PART_ADVANCE,
    PARA_PART_HOLD
};

typedef struct {
    EnemyMember member;
    int reserved;
    EnemyActionTiming *timing;
} ParachutistMember;

#define PARACHUTIST(t) ((ParachutistMember *)(t))

/* the frame of parachutist_extra_motion at which the part stops following its
 * member */
#define PARA_PART_RELEASE_FRAME 14

/* give the parachutist at task its part, a child task. the part rides with
 * the member, posed with it, until the member lands and enters
 * PARA_DECELERATE. it then plays parachutist_extra_motion once, and follows
 * the member until PARA_PART_RELEASE_FRAME. the first cull after that clip
 * ends deletes it */
void create_parachutist_member_part(Task *);

extern Vec3 *parachutist_formations[], *parachutist_offsets[];

extern EnemyMovement parachutist_movement;
extern EnemyActionTiming parachutist_timing;
extern JointPoints *parachutist_joint_targets;
extern TaskCallback parachutist_actions[], parachutist_motion_steps[];

/* the part takes [0] while it rides with its member, and [1] from
 * PARA_PART_ADVANCE on */
extern BoundingSphere parachutist_part_bounds[2];
/* indexed by enum ParaPartState */
extern TaskCallback parachutist_part_states[];

#endif
