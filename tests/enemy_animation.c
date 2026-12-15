#include <assert.h>
#include "enemy/enemy_variant.h"
#include "enemy/rivals/scene_trio.h"
#include "motion/bake.h"
#include "motion/mix.h"

void animate_vehicle(Task *task);

static Vehicle vehicle;
static Trio trio;
static EnemyTask owner;
static Model model;
static Motion pose, source, overlay;
static int steps, copies, layers, mixes;

int copy_motion_frame(Model *m, Motion *out, int frame, Motion *src,
                      unsigned index)
{
    assert(m == &model && out == &pose && frame == 0 && src == &source);
    assert(index == (copies ? 10U : 7U));
    ++copies;
    return 1;
}

int bake_layers(Model *m, Motion *out, int frame, Motion *base,
                float base_frame, Motion *turn, float turn_frame)
{
    assert(m == &model && out == &pose && frame == 0 && base == &source);
    assert(base_frame == 8.25F && turn == &overlay && turn_frame == 1.5F);
    ++layers;
    return 1;
}

int bake_mix(Model *m, Motion *out, int frame, Motion *base, float base_frame,
             Motion *other, float other_frame, float weight)
{
    assert(m == &model && out == &pose && frame == 0 && base == &source);
    assert(base_frame == 9.25F && other == &overlay && other_frame == 3.5F);
    assert(weight == 0.375F);
    ++mixes;
    return 1;
}

static void step_vehicle(Task *task)
{
    assert(task == &vehicle.task && vehicle.last_state == 1);
    if (!steps) {
        assert(!vehicle.started && !vehicle.turn);
        assert(vehicle.frame == 0 && vehicle.turn_frame == 0);
        vehicle.started = 1;
        vehicle.motion = &source;
        vehicle.frame = 7.75F;
    } else if (steps == 1) {
        assert(vehicle.started && vehicle.frame == 7.75F);
        vehicle.frame += 0.5F;
        vehicle.turn = &overlay;
        vehicle.turn_frame = 1.5F;
    } else {
        assert(vehicle.turn == &overlay && vehicle.turn_frame == 1.5F);
        vehicle.frame = 10.75F;
        vehicle.turn = 0;
    }
    ++steps;
}

static void step_trio(Task *task)
{
    assert(task == &trio.task && trio.previous_animation == TRIO_ANIM_REACT);
    if (!steps) {
        /* a trio's new animation keeps frame and blend_frame, unlike a
         * vehicle's new state. it clears only started and blend */
        assert(!trio.started && !trio.blend);
        assert(trio.frame == 7.75F && trio.blend_frame == 3.5F);
        trio.started = 1;
        trio.motion = &source;
    } else if (steps == 1) {
        assert(trio.started && trio.frame == 7.75F);
        trio.frame += 1.5F;
        trio.blend = &overlay;
        trio.weight = 0.375F;
    } else {
        assert(trio.blend == &overlay && trio.weight == 0.375F);
        trio.frame = 10.75F;
        trio.blend = 0;
    }
    ++steps;
}

TaskCallback trio_motion_steps[3] = {[TRIO_ANIM_REACT] = step_trio};

int main(void)
{
    TaskCallback states[] = {0, step_vehicle};

    vehicle.states = states;
    vehicle.state = 1;
    vehicle.model = &model;
    vehicle.base = &pose;
    vehicle.started = 4;
    vehicle.turn = &overlay;
    vehicle.frame = vehicle.turn_frame = 12;
    /* ENEMY_DEPARTED or ENEMY_HIDDEN skips the step and the pose, and another
     * flag doesn't */
    vehicle.point.flags = ENEMY_DEPARTED;
    animate_vehicle(&vehicle.task);
    vehicle.point.flags = ENEMY_HIDDEN;
    animate_vehicle(&vehicle.task);
    assert(!steps && !copies && !layers && !vehicle.last_state);
    assert(vehicle.started == 4 && vehicle.turn == &overlay);
    vehicle.point.flags = MEMBER_CAN_ATTACK;
    animate_vehicle(&vehicle.task);
    assert(steps == 1 && copies == 1 && !layers);
    animate_vehicle(&vehicle.task);
    assert(steps == 2 && copies == 1 && layers == 1);
    animate_vehicle(&vehicle.task);
    assert(steps == 3 && copies == 2 && layers == 1);

    steps = copies = 0;
    trio.enemy = &owner;
    trio.model = &model;
    trio.pose = &pose;
    trio.animation = TRIO_ANIM_REACT;
    trio.started = 3;
    trio.blend = &overlay;
    trio.frame = 7.75F;
    trio.blend_frame = 3.5F;
    owner.flags = ENEMY_HIDDEN;
    animate_scene_enemy(&trio.task);
    owner.flags = ENEMY_DEPARTED;
    animate_scene_enemy(&trio.task);
    assert(!steps && !copies && !mixes &&
           trio.previous_animation == TRIO_ANIM_IDLE);
    assert(trio.started == 3 && trio.blend == &overlay);
    owner.flags = ENEMY_MATCH_LEADER;
    animate_scene_enemy(&trio.task);
    assert(steps == 1 && copies == 1 && !mixes);
    animate_scene_enemy(&trio.task);
    assert(steps == 2 && copies == 1 && mixes == 1);
    animate_scene_enemy(&trio.task);
    assert(steps == 3 && copies == 2 && mixes == 1);
    return 0;
}
