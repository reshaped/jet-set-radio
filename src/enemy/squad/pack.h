#ifndef JGR_PACK_H
#define JGR_PACK_H

#include "enemy/squad/enemy_member.h"

enum DogAction {
    DOG_JUMP_A = 17,
    DOG_JUMP_B = 18,
    DOG_BEGIN_JUMP = 19,
    DOG_LAUNCH = 20,
    DOG_RESUME = 21
};

enum DogAnimation {
    DOG_ANIM_MOVE = 1,
    DOG_ANIM_STRIDE = 4,
    DOG_ANIM_TAKEOFF = 5,
    DOG_ANIM_LAND = 7,
    DOG_ANIM_BEGIN_ACTION = 16,
    DOG_ANIM_SELECT_ACTION = 17,
    DOG_ANIM_ACTION_LAND = 18,
    DOG_ANIM_ACTION_END = 19,
    DOG_ANIM_AIRBORNE = 20
};

/* the clips of a dog's motions[], by index. DOG_CLIP_TILT is a layer that
 * tilt_pack_member adds to the pose. a moving dog plays DOG_CLIP_PACE up to
 * PACE_CLIP_MAX_SPEED, 15 km/h, and DOG_CLIP_RUN faster. grab slot 0 acts
 * with DOG_CLIP_LEAD_ACTION, and the other slots with DOG_CLIP_ACTION */
#define DOG_CLIP_WAKE 0
#define DOG_CLIP_TILT 1
#define DOG_CLIP_RUN 4
#define DOG_CLIP_IDLE 6
#define DOG_CLIP_STRIDE 7
#define DOG_CLIP_TAKEOFF 8
#define DOG_CLIP_LAND 9
#define DOG_CLIP_AIRBORNE 10
#define DOG_CLIP_ACTION 11
#define DOG_CLIP_LEAD_ACTION 12
#define DOG_CLIP_PACE 13
#define PACE_CLIP_MAX_SPEED (1.38888896F * MOTION_STEP)

typedef struct {
    EnemyMember member;
    int angle; /* follows the turn from its heading to its squad's */
    Vec3 pace_points[2]; /* the two points it paces between while it waits */
    int pace_index; /* the one it heads for */
} PackMember;

#define PACK(t) ((PackMember *)(t))

/* add a frame of DOG_CLIP_TILT to the pose. PackMember.angle picks the
 * frame, from a quarter turn one way to a quarter turn the other. at angle 0,
 * or without that clip, the pose stays */
void tilt_pack_member(Task *);

static inline void play_pack_motion(EnemyMember *v, int id, int clamp)
{
    if (!v->started) {
        v->base = v->motions[id];
        v->frame = 0;
        ++v->started;
    } else {
        advance_motion(v->base, &v->frame, 1, clamp);
    }
}

extern Vec3 *pack_formations[], pack_turn_offsets[], pack_action_offsets[];

extern EnemyMovement pack_movement;
extern EnemyTiming pack_timing;
extern TaskCallback pack_actions[], pack_motions[];

extern BoundingSphere pack_bounds;
/* grab slot 0 takes entry 0 of pack_action_offsets, pack_action_ranges and
 * pack_turn_offsets, and the other slots entry 1. pack_turn_angle turns
 * only slot 0's offset on release */
extern float pack_action_ranges[];
extern int pack_turn_angle;
extern CollisionModel pack_capsule_model, pack_alt_capsule_model;
extern Vec3 pack_pace_offsets[5][2];

/* a waiting dog paces at PACE_SPEED, 7 km/h. a tick turns its heading by at
 * most PACE_TURN_STEP, 6 degrees. PackMember.angle follows by at most
 * PACE_ANGLE_STEP, 5 degrees a tick */
#define PACE_SPEED (0.64814818F * MOTION_STEP)
#define PACE_TURN_STEP 0x444
#define PACE_ANGLE_STEP 0x38e

/* move a waiting dog a tick along its heading, turned toward
 * PackMember.pace_points[pace_index]. within movement->min_step of that point
 * it heads for the other. PackMember.angle follows, within a quarter turn */
void move_pack_member(Task *task);

#endif
