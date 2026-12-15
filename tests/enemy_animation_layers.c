#include <assert.h>
#include <string.h>
#include "enemy/tank/tank.h"
#include "enemy/helicopter/helicopter.h"
#include "enemy/squad/squad_member.h"
#include "motion/add.h"
#include "motion/mix.h"

void animate_squad_member(SquadMember *);
void update_helicopter_motion(Helicopter *);

static Tank actor;
static Helicopter vehicle;
static SquadMember member;
static EnemyTask enemy;
static Model model;
static Motion pose, source, layer, overlay, loop, cycle, blend, first, second,
    add;
static Motion part, accel;
static Motion *motions[] = {0, &cycle};
Motion *rocket_part_motions[4] = {&part, 0, &accel, 0};

static int reset, finish_second, finish_part;
/* the stub calls a run expects, a letter each, in order. each stub names
 * its letter in its call to expect */
static const char *events;

static void expect(char event)
{
    assert(*events == event);
    ++events;
}

int copy_motion_frame(Model *m, Motion *out, int frame, Motion *src,
                      unsigned index)
{
    assert(m == &model && out == &pose && !frame && src == &source &&
           index == 7);
    expect('C');
    return 1;
}

int bake_layers(Model *m, Motion *out, int frame, Motion *base,
                float base_frame, Motion *other, float other_frame)
{
    assert(m == &model && out == &pose && !frame);
    if (base == &source) {
        assert(base_frame == 7.75F && other == &layer && other_frame == 2.5F);
        expect('L');
    } else {
        assert(base == &pose && base_frame == 0);
        if (other == &loop) {
            assert(other_frame == vehicle.loop_frame);
            expect('R');
        } else {
            assert(other == &overlay && other_frame == 3.25F);
            expect('O');
        }
    }
    return 1;
}

int bake_mix(Model *m, Motion *out, int frame, Motion *base, float base_frame,
             Motion *other, float other_frame, float weight)
{
    assert(m == &model && out == &pose && !frame && base == &source);
    assert(base_frame == 7.75F && other == &blend && other_frame == 2 &&
           weight == 0.75F);
    expect('M');
    return 1;
}

int bake_additive(Model *m, Motion *out, int frame, Motion *base,
                  float base_frame, Motion *other, float other_frame)
{
    assert(m == &model && out == &pose && !frame && base == &pose &&
           !base_frame);
    assert(other == &add && other_frame == member.additive_frame);
    expect('A');
    return 1;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(speed == 1);
    if (motion == &cycle) {
        assert(frame == &vehicle.loop_frame && clamp == MOTION_LOOP);
        expect('r');
    } else if (motion == &first) {
        assert(frame == &actor.first_frame && clamp == MOTION_CLAMP);
        expect('1');
    } else if (motion == &second) {
        assert(frame == &actor.second_frame && clamp == MOTION_CLAMP);
        expect('2');
    } else if (motion == &add) {
        assert(frame == &member.additive_frame && clamp == MOTION_LOOP);
        expect('a');
    } else {
        assert(frame == &member.part_frame && clamp == MOTION_CLAMP);
        if (motion == &accel) {
            assert(*frame == 0 || *frame == 1);
            expect('F');
        } else {
            assert(motion == &part);
            expect('P');
        }
    }
    ++*frame;
    return motion == &first || (motion == &second && finish_second) ||
           (motion == &accel && finish_part);
}

static void tank_base(Tank *tank)
{
    assert(tank == &actor && actor.animation == actor.previous_animation);
    if (reset) {
        assert(!actor.started && !actor.frame && !actor.layer &&
               !actor.layer_frame);
    }
    actor.frame = 7.75F;
    expect('B');
}

static void tank_overlay(Tank *tank)
{
    assert(tank == &actor);
    expect('S');
}

void pose_tank_barrel(Tank *v)
{
    assert(v == &actor && v->barrel_yaw == -3);
    expect('T');
}

TankAction tank_motion_steps[TANK_ANIM_COUNT] = {
    [TANK_ANIM_START] = tank_base,
    [TANK_ANIM_OVERLAY_ENTER] = tank_overlay,
};

static void run_tank(const char *sequence)
{
    events = sequence;
    animate_tank(&actor);
    assert(!*events);
}

static void test_tank(void)
{
    actor.animation = TANK_ANIM_START;
    actor.overlay = TANK_ANIM_NO_OVERLAY;
    actor.started = 1;
    actor.frame = actor.layer_frame = 4;
    actor.motion = &source;
    actor.pose = &pose;
    actor.model = &model;
    actor.layer = &layer;
    actor.first = &first;
    actor.second = &second;
    actor.second_frame = 37;
    actor.point.flags = ENEMY_DEPARTED;
    run_tank("");
    assert(actor.started && actor.layer == &layer);
    reset = 1;
    actor.point.flags = 0;
    run_tank("B12C");
    assert(!actor.first && actor.second && !actor.fade && actor.parity == 1);
    reset = 0;
    actor.point.flags = TANK_CULLED;
    run_tank("B2");
    assert(actor.second_frame == 39 && actor.fade == -0.025F &&
           actor.parity == 1);
    actor.point.flags = 0;
    actor.fade = -0.99F;
    actor.layer = &layer;
    actor.layer_frame = 2.5F;
    actor.barrel_yaw = -3;
    actor.overlay = TANK_ANIM_OVERLAY_ENTER;
    actor.overlay_motion = &overlay;
    actor.overlay_frame = 3.25F;
    finish_second = 1;
    run_tank("B2LTSO");
    assert(!actor.second && actor.fade == -1 && !actor.parity);
}

static void helicopter_base(Task *task)
{
    assert(task == &vehicle.task && vehicle.last_step == vehicle.step);
    if (reset) {
        assert(!vehicle.started && !vehicle.frame && !vehicle.blend &&
               !vehicle.blend_frame);
    }
    vehicle.frame = 7.75F;
    expect('B');
}

void update_helicopter_layer(Helicopter *v)
{
    assert(v == &vehicle);
    expect('S');
}

TaskCallback helicopter_motion_steps[] = {
    [HELICOPTER_ANIM_START_DESCENT] = helicopter_base,
};

static void run_helicopter(unsigned flags, const char *sequence)
{
    enemy.flags = flags;
    events = sequence;
    update_helicopter_motion(&vehicle);
    assert(!*events);
}

static void test_helicopter(void)
{
    vehicle.enemy = &enemy;
    vehicle.model = &model;
    vehicle.baked = &pose;
    vehicle.motion = &source;
    vehicle.blend = &blend;
    vehicle.loop = &loop;
    vehicle.motions = motions;
    vehicle.loop_frame = 5;
    vehicle.frame = vehicle.blend_frame = 4;
    vehicle.started = 1;
    vehicle.step = HELICOPTER_ANIM_START_DESCENT;
    run_helicopter(ENEMY_HIDDEN, "");
    assert(vehicle.started && !vehicle.last_step);
    reset = 1;
    run_helicopter(HELICOPTER_DETAIL_ACTIVE | HELICOPTER_DRAW_PARTS, "BS");
    assert(vehicle.loop_frame == 5);
    reset = 0;
    run_helicopter(0, "BCRr");
    assert(vehicle.loop_frame == 6);
    vehicle.blend = &blend;
    vehicle.blend_frame = 2;
    vehicle.mix = 0.75F;
    vehicle.layer = &overlay;
    vehicle.layer_frame = 3.25F;
    run_helicopter(HELICOPTER_DETAIL_ACTIVE, "BSMORr");
    assert(vehicle.loop_frame == 7);
}

static void squad_base(SquadMember *v)
{
    assert(v == &member && v->previous_animation == v->animation);
    if (reset) {
        assert(!v->animation_started && !v->additive_motion);
    }
    expect('B');
}

static void squad_overlay(SquadMember *v)
{
    assert(v == &member && v->previous_overlay == v->overlay &&
           !v->overlay_started);
    expect('S');
}

SquadState squad_animations[STANCE_ANIM_LAYER_FINISH + 1] = {
    [STANCE_ANIM_IDLE] = squad_base,
    [STANCE_ANIM_BASE_START] = squad_overlay,
    [STANCE_ANIM_BASE_LOOP] = squad_overlay,
    [STANCE_ANIM_BASE_FINISH] = squad_overlay,
    [STANCE_ANIM_LAYER_START] = squad_overlay,
};

static void run_squad(int slot, const char *sequence)
{
    member.overlay_started = 1;
    member.overlay = slot;
    events = sequence;
    animate_squad_member(&member);
    assert(!*events);
}

static void test_squad(void)
{
    member.model = &model;
    member.motion = &source;
    member.pose = &pose;
    member.frame = 7.75F;
    member.animation = STANCE_ANIM_IDLE;
    member.animation_started = 1;
    member.additive_motion = &add;
    member.point.flags = ENEMY_HIDDEN;
    run_squad(STANCE_ANIM_NO_OVERLAY, "");
    assert(member.animation_started && member.additive_motion);
    member.point.flags = 0;
    reset = 1;
    run_squad(STANCE_ANIM_NO_OVERLAY, "BC");
    reset = 0;
    member.overlay_motion = &layer;
    member.overlay_frame = 2.5F;
    member.additive_motion = &add;
    member.additive_frame = 3.25F;
    member.part_motion = &part;
    member.part_frame = 4;
    member.point.speed = 1.66666663F;
    run_squad(STANCE_ANIM_BASE_START, "SLAaP");
    assert(member.part_frame == 5 && member.additive_frame == 4.25F);
    member.point.speed = 2;
    run_squad(STANCE_ANIM_BASE_LOOP, "SLAaF");
    assert(member.part_frame == 1 && member.part_motion == &accel);
    finish_part = 1;
    run_squad(STANCE_ANIM_BASE_FINISH, "SLAaF");
    assert(!member.part_frame && member.part_motion == &part);
    member.part_motion = 0;
    run_squad(STANCE_ANIM_LAYER_START, "BSLAa");
}

int main(void)
{
    test_tank();
    test_helicopter();
    test_squad();
    return 0;
}
