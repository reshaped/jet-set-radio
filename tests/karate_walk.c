#include <assert.h>
#include <math.h>
#include "enemy/karate/karate.h"
#include "enemy/enemy_sound.h"
#include "motion/mix.h"

void guard_motion_walk(Task *);

static EnemyMember member;
static Model model;
static Motion walk, run, current, secondary;
static Motion *motions[24];
static EnemyTask enemy;
static SquadTask squad;
static SoundEffect footstep;
static int copies, advances, plays, fail_sound;
static float rate, next_stride_frame;

int copy_motion_frame(Model *m, Motion *out, int frame, Motion *src,
                      unsigned index)
{
    assert(m == &model && out == &secondary && !frame);
    assert(src == &current && !index);
    ++copies;
    return 1;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(motion == &walk && frame == &member.stride_frame &&
           clamp == MOTION_LOOP);
    rate = speed;
    *frame = next_stride_frame;
    ++advances;
    return 1;
}

SoundEffect *play_enemy_cue_sound(Task *parent, Vec3 *position, int type,
                                  int cue, int variant)
{
    assert(parent == &member.task && position == &member.point.position);
    assert(type == 10 && cue == ENEMY_CUE_MOVE && variant == 1 &&
           !member.sound_b);
    assert(member.stride_frame == next_stride_frame);
    ++plays;
    return fail_sound ? 0 : &footstep;
}

/* run one walk update, whose advance_motion call sets member.stride_frame
 * to stride_frame */
static void update(float stride_frame)
{
    next_stride_frame = stride_frame;
    guard_motion_walk(&member.task);
}

int main(void)
{
    member.model = &model;
    member.motion = &current;
    member.secondary = &secondary;
    member.motions = motions;
    motions[MEMBER_CLIP_STRIDE] = &walk;
    motions[MEMBER_CLIP_FAST_STRIDE] = &run;
    member.group = &squad;
    squad.enemy = &enemy;
    enemy.type = 10;
    update(1);
    assert(copies == 1 && advances == 1 && member.started == 1 && rate == 1);
    assert(member.base == &walk && member.blend == &secondary &&
           member.frame == 1 && !member.blend_frame);
    assert(member.weight == 0.8F && member.fade_weight == 0.8F &&
           !member.stride_weight);
    /* standing still with an unchanged yaw switches to MEMBER_ANIM_IDLE */
    member.animation = 7;
    update(2);
    assert(member.animation == MEMBER_ANIM_IDLE && advances == 1);

    /* the walk advances at 0.7 while fade_weight runs down. stride_weight
     * then moves 0.1 a tick toward the speed's share of 1.389 MOTION_STEP,
     * at most 1. it snaps there once within 0.1. the walk then advances at
     * 0.7 + 0.3 * stride_weight */
    member.point.speed = 3;
    member.fade_weight = 0.05F;
    update(2);
    assert(!member.fade_weight && !member.weight && rate == 0.7F);
    update(3.99F);
    assert(member.blend == &run && member.frame == 2 &&
           member.blend_frame == 2);
    assert(member.weight == 0.1F && fabsf(rate - 0.73F) < 1e-6F && !plays);
    /* a footstep plays when stride_frame lands in [4, 5) or [16, 17) while
     * sound_b is empty. a play that fails leaves it empty */
    fail_sound = 1;
    update(4);
    assert(plays == 1 && !member.sound_b);
    fail_sound = 0;
    update(4.99F);
    assert(plays == 2 && member.sound_b == &footstep);
    update(16);
    assert(plays == 2);
    member.sound_b = 0;
    update(5);
    update(17);
    assert(plays == 2);
    member.stride_weight = 0.98F;
    update(16);
    assert(plays == 3 && member.sound_b == &footstep && member.weight == 1);
    member.point.speed = 0.1F;
    update(18);
    assert(member.weight == 0.9F && copies == 1);
    return 0;
}
