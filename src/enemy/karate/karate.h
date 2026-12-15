#ifndef JGR_KARATE_H
#define JGR_KARATE_H

#include "enemy/enemy_resources.h"
#include "enemy/guard/enemy_guard.h"
#include "enemy/squad/enemy_member.h"

/* guard_actions' indices. GUARD_MEMBER_APPROACH must equal MEMBER_MOVE,
 * which member_action_wake and member_action_decelerate set. the member
 * approaches until group->enemy->flags holds ENEMY_ATTACK_REQUEST. it then
 * turns toward the skater for half a second and chooses an attack. it
 * approaches again once the request clears */
enum GuardMemberAction {
    GUARD_MEMBER_APPROACH = 3,
    GUARD_MEMBER_TURN = 4,
    GUARD_MEMBER_WAIT_FOR_ATTACK = 5
};

/* guard_motions' indices. each attack sets MEMBER_ANIM_IDLE once its clip
 * ends, and clears ENEMY_ATTACK_REQUEST from group->enemy->flags */
enum GuardAnimation {
    GUARD_ANIM_CHOOSE_ATTACK = 4,
    GUARD_ANIM_RAISED_ATTACK = 20,
    GUARD_ANIM_LOW_ATTACK = 21
};

/* guard_motion_choose_attack takes the raised attack where the skater
 * stands more than this far above the guard. it takes the low attack
 * otherwise */
#define GUARD_RAISED_ATTACK_HEIGHT 5.0F

/* karate_motions' attack clips */
#define GUARD_CLIP_RAISED_ATTACK 25
#define GUARD_CLIP_LOW_ATTACK 26

/* play_enemy_sound codes. the high half is the group, 6, and the low
 * half the sample */
#define GUARD_SFX_WAKE 0x60000
#define GUARD_SFX_DISPATCH 0x60001
#define GUARD_SFX_ATTACK 0x60002
#define GUARD_SFX_LOW_ATTACK 0x60003
#define GUARD_SFX_MOVE 0x60007

/* action_data[0]'s values. each indexes guard_joint_targets, whose entry
 * holds a point on the joint the name gives. register_guard_collision
 * places member.extra at that point */
#define GUARD_EXTRA_JOINT_5 0
#define GUARD_EXTRA_JOINT_10 1
#define GUARD_EXTRA_JOINT_13 2

/* the guard group's only member, which setup_enemy_guard creates. the
 * attack motions set first and second to karate_extra_motions clips, and
 * clear each at its clip's end. extra_hits is member.extra's hit list.
 * nothing reads extra_model: the draws use karate_extra_model */
typedef struct GuardMember {
    EnemyMember member;
    Model *extra_model;
    Motion *first, *second;
    float first_frame, second_frame;
    Hit *extra_hits;
} GuardMember;

#define GUARD(t) ((GuardMember *)(t))

void init_guard_member(Task *);
void destroy_guard_member(Task *);
void register_guard_collision(Task *task);
/* the member's before_draw. it draws karate_extra_model in the pose of
 * first and of second, each while it is set */
void draw_guard_extra(Task *task);

/* guard_formations[count - 1] holds an offset for each of count members,
 * then the group's goal. setup_enemy_guard makes one member, so only
 * guard_formations[0] exists */
extern Vec3 *guard_formations[];
extern EnemyMovement guard_movement;
extern TaskCallback guard_actions[];
extern TaskCallback guard_motions[];
extern BoundingSphere guard_bounds;
extern CollisionModel guard_alt_capsule_model;
extern CollisionModel guard_capsule_model;
extern CollisionModel guard_sphere_model;

void guard_motion_walk(Task *);
void guard_motion_choose_attack(Task *);
void guard_motion_raised_attack(Task *);
void guard_motion_low_attack(Task *);
void guard_member_approach(Task *);
void guard_member_turn(Task *);
void guard_member_wait_for_attack(Task *);

#endif
