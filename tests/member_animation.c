#include <assert.h>
#include "enemy/fire_squad/trail.h"
#include "enemy/enemy_sound.h"
#include "motion/mix.h"
#include "motion/bake.h"

void fire_squad_trail_motion(Task *);

static FireSquadMember actor;
static FireSquadTrail trail;
static SoundEffect sound;
static EnemyTask enemy;
static SquadTask squad;
static Model model;
static Motion base, layer, blend, out;
static Motion *motions[27];
static TaskCallback animations[23];
static int creates, plays, advances, dispatches, copies, mixes, layers;
static int expect_reset, request_layers, fail_sound;

FireSquadTrail *
create_fire_squad_member_trail(Task *parent, FireSquadSource *source, int fast)
{
    assert(parent == &actor.member.task && source == &actor.source &&
           fast == -3);
    assert(actor.member.started == 1 && actor.member.base == &base);
    ++creates;
    return &trail;
}

SoundEffect *play_enemy_cue_sound(Task *parent, Vec3 *position, int type,
                                  int cue, int variant)
{
    assert(parent == &actor.member.task &&
           position == &actor.member.point.position);
    assert(type == 16 && cue == ENEMY_CUE_ATTACK && variant == 1);
    assert(actor.trail == &trail && !actor.member.sound);
    ++plays;
    return fail_sound ? 0 : &sound;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(motion == &base && frame == &actor.member.frame && speed == 1 &&
           !clamp);
    *frame += speed;
    ++advances;
    return 1;
}

static void dispatch(Task *task)
{
    EnemyMember *member = MEMBER(task);
    assert(member == &actor.member &&
           member->previous_animation == member->animation);
    if (expect_reset) {
        assert(!member->started && !member->frame && !member->blend_frame);
        assert(!member->overlay && !member->blend);
    }
    if (request_layers) {
        member->blend = &blend;
        member->overlay = &layer;
        member->frame = 1.75F;
        member->blend_frame = 2.5F;
        member->weight = 0.25F;
        member->overlay_frame = 5;
    }
    ++dispatches;
}

int copy_motion_frame(Model *object, Motion *target, int frame, Motion *source,
                      unsigned index)
{
    assert(object == &model && target == &out && frame == 0);
    assert(source == &base && index == (unsigned)actor.member.frame);
    ++copies;
    return 1;
}

int bake_mix(Model *object, Motion *target, int frame, Motion *source,
             float source_frame, Motion *other, float other_frame, float weight)
{
    assert(object == &model && target == &out && !frame);
    assert(source == &base && source_frame == 1.75F);
    assert(other == &blend && other_frame == 2.5F && weight == 0.25F);
    ++mixes;
    return 1;
}

int bake_layers(Model *object, Motion *target, int frame, Motion *source,
                float source_frame, Motion *other, float other_frame)
{
    assert(object == &model && target == &out && !frame);
    assert(source == &out && !source_frame && other == &layer &&
           other_frame == 5);
    assert(mixes > layers);
    ++layers;
    return 1;
}

static void test_trail(void)
{
    EnemyMember *member = &actor.member;
    member->motions = motions;
    motions[26] = &base;
    member->animation = 21;
    actor.fast = -3;
    enemy.type = 16;
    fire_squad_trail_motion(&member->task);
    assert(creates == 1 && plays == 1 && !advances && member->sound == &sound);
    fire_squad_trail_motion(&member->task);
    assert(member->animation == 21 && member->frame == 1 && advances == 1);
    trail.flags = TRAIL_RETRACTING;
    fire_squad_trail_motion(&member->task);
    assert(member->animation == 22 && member->frame == 2 && advances == 2);
    member->started = 0;
    fire_squad_trail_motion(&member->task);
    assert(creates == 2 && plays == 1 && member->sound == &sound);
    member->started = 0;
    member->sound = 0;
    fail_sound = 1;
    fire_squad_trail_motion(&member->task);
    assert(creates == 3 && plays == 2 && !member->sound);
}

static void test_animation(void)
{
    EnemyMember *member = &actor.member;
    member->model = &model;
    member->motion = &out;
    member->base = &base;
    member->animations = animations;
    animations[1] = animations[2] = dispatch;
    member->animation = 1;
    member->previous_animation = 0;
    member->frame = 3;
    member->blend_frame = 4;
    member->started = 1;
    member->overlay = &layer;
    member->blend = &blend;
    member->point.flags = ENEMY_HIDDEN;
    animate_enemy_member(&member->task);
    member->point.flags = ENEMY_DEPARTED;
    animate_enemy_member(&member->task);
    assert(!dispatches && member->frame == 3 && member->started == 1 &&
           !copies);
    member->point.flags = 0;
    expect_reset = 1;
    animate_enemy_member(&member->task);
    assert(dispatches == 1 && copies == 1 && !mixes && !layers);
    expect_reset = 0;
    member->frame = 6.75F;
    animate_enemy_member(&member->task);
    assert(member->frame == 6.75F && copies == 2);
    expect_reset = request_layers = 1;
    member->animation = 2;
    animate_enemy_member(&member->task);
    assert(dispatches == 3 && mixes == 1 && layers == 1 && copies == 2);
    expect_reset = request_layers = 0;
    member->point.flags = MEMBER_CULLED;
    enemy.type = 4;
    animate_enemy_member(&member->task);
    assert(dispatches == 4 && mixes == 1 && layers == 1);
    enemy.type = ENEMY_FLAME;
    animate_enemy_member(&member->task);
    assert(dispatches == 5 && mixes == 2 && layers == 2);
}

int main(void)
{
    actor.member.group = &squad;
    squad.enemy = &enemy;
    test_trail();
    test_animation();
    return 0;
}
