#ifndef JGR_BOMB_MEMBER_H
#define JGR_BOMB_MEMBER_H

#include "enemy/squad/enemy_member.h"

/* the approach takes MEMBER_MOVE's slot. the bomber's other states and its
 * animations follow the common ones */
enum BombAction { BOMB_APPROACH = 3, BOMB_IDLE = 19, BOMB_RECOVER = 20 };

enum BombAnimation { BOMB_ANIM_EXTRA = 20, BOMB_ANIM_LOOP = 21 };

typedef struct {
    EnemyMember member;
    Motion *extra_motion;
    float extra_frame;
    /* only an ENEMY_BOMBER_ALT member has pulses. they ride joints 9 and 11 */
    Task *pulses[2];
} BombMember;

#define BOMB_MEMBER(t) ((BombMember *)(t))

/* the argument is the squad's EnemyType */
void init_bomb_member(Task *, void *);
void update_bomb_member(Task *);
void draw_bomb_member(Task *);

extern TaskCallback bomb_motion_steps[];
extern Vec3 *bomb_formations[];
extern EnemyMovement bomb_movement;
extern EnemyTiming bomb_timing;
extern EnemyMovement bomb_fast_movement;
extern EnemyTiming bomb_fast_timing;
extern JointPoints *bomb_joint_targets;
extern TaskCallback bomb_actions[];

/* once bomb_extra_motion ends, the member leaves its chain and its task is
 * deleted. the squad departs with its last member */
void bomb_member_motion_extra(Task *);
void bomb_member_motion_loop(Task *);
void bomb_member_wait(Task *);
void bomb_member_approach(Task *);
void bomb_member_airborne(Task *);
void bomb_member_noop(Task *);
void bomb_member_recover(Task *);
void register_bomb_member_segment(Task *);

#endif
