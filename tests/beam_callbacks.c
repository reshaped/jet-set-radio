#include <assert.h>
#include "enemy/beam/beam.h"
#include "enemy/enemy_shared_effect.h"
#include "motion/mix.h"
#include "motion/bake.h"

void beam_track(Task *);

static BeamTask beam;
static EnemyTask enemy;
static Player player;
static Model model;
static Motion pose, source, blend, overlay;
static Hit hit;
static int path, in_range, can_target, effects, aims, queries;
static int steps, copies, mixes, layers, expect_cleared;

BeamSettings enemy_beam_settings;
unsigned enemy_history_index;
Vec3 enemy_player_history[PLAYER_HISTORY];
int enemy_marker_requested, enemy_marker_animation_requested;

int poll_enemy_trigger(EnemyTask *owner)
{
    assert(owner == &enemy && enemy_marker_requested == 1);
    return path;
}

int beam_player_ahead_in_range(Task *task)
{
    assert(task == &beam.task && path);
    return in_range;
}

int enemy_can_target_player(void)
{
    ++queries;
    return can_target;
}

void create_enemy_beam_effect(Vec3 *position, Vec3 *target, int mode,
                              unsigned type, int *result)
{
    assert(position == &beam.origin &&
           target == &enemy_player_history[enemy_history_index]);
    assert(mode == BEAM_PROBE && type == 30 && result == &beam.blocked);
    assert((enemy.flags & (SNIPER_AIM_STARTED | SNIPER_LOCKED)) ==
           (SNIPER_AIM_STARTED | SNIPER_LOCKED));
    ++effects;
}

void aim_beam_task(Task *task)
{
    assert(task == &beam.task);
    assert(!!(enemy.flags & SNIPER_HIT) == !!beam.beam_hits);
    ++aims;
}

static void update(void)
{
    int before = aims;
    enemy_marker_requested = enemy_marker_animation_requested = 0;
    beam_track(&beam.task);
    assert(aims == before + 1 && enemy_marker_requested == 1);
}

static void test_history(void)
{
    enemy.player = &player;
    enemy.type = 30;
    enemy_beam_settings.history_scale = 2;
    enemy_beam_settings.cooldown = 71;
    enemy_beam_settings.lock_ticks = 10;
    enemy_history_index = 2;
    player.speed = 2.25F;
    enemy.timer = 12;
    update();
    assert(beam.history_index == 28 && beam.state == SNIPER_CHECK_PATH &&
           !enemy.timer);
    path = in_range = 1;
    enemy_history_index = 29;
    player.speed = 15;
    beam.beam_hits = &hit;
    update();
    assert(!beam.history_index && beam.state == SNIPER_AIM_RETREAT &&
           beam.animation == SNIPER_ANIM_BEGIN_RETREAT);
    in_range = 0;
    enemy_history_index = 11;
    enemy.timer = 1;
    beam.beam_hits = 0;
    update();
    assert(beam.history_index == 12 && beam.state == SNIPER_FIRE &&
           enemy.timer == 71);
    enemy.timer = 12;
    player.speed = 1;
    update();
    assert(!effects && enemy.timer == 11);
    update();
    assert(effects == 1 && beam.history_index == 9 &&
           !enemy_marker_animation_requested);
    can_target = 1;
    update();
    assert(effects == 1 && enemy_marker_animation_requested && queries == 1);
    player.state = PLAYER_STATE_SKATE;
    player.boost_timer = 1;
    update();
    assert(!enemy_marker_animation_requested &&
           !(enemy.flags & SNIPER_LOCKED) && queries == 1);
    enemy.flags |= SNIPER_LOCKED;
    beam.blocked = 1;
    update();
    assert(!(enemy.flags & SNIPER_LOCKED) && queries == 1);
    beam.blocked = player.boost_timer = can_target = 0;
    enemy.flags |= SNIPER_LOCKED;
    update();
    assert(!(enemy.flags & SNIPER_LOCKED) && queries == 2 && effects == 1);
}

static void step(Task *task)
{
    assert(task == &beam.task && beam.previous_animation == beam.animation);
    if (expect_cleared) {
        assert(!beam.started && !beam.blend_motion && !beam.overlay_motion);
    }
    ++steps;
}

TaskCallback enemy_beam_animations[] = {0, step};

int copy_motion_frame(Model *object, Motion *out, int frame, Motion *in,
                      unsigned index)
{
    assert(object == &model && out == &pose && !frame && in == &source &&
           index == 7);
    ++copies;
    return 1;
}

int bake_mix(Model *object, Motion *out, int frame, Motion *in, float time,
             Motion *other, float other_time, float weight)
{
    assert(object == &model && out == &pose && !frame && in == &source &&
           time == 7.75F);
    assert(other == &blend && other_time == 3 && weight == 0.25F);
    ++mixes;
    return 1;
}

int bake_layers(Model *object, Motion *out, int frame, Motion *in, float time,
                Motion *other, float other_time)
{
    assert(object == &model && out == &pose && !frame && in == &pose && !time);
    assert(other == &overlay && other_time == 5 && mixes == 1);
    ++layers;
    return 1;
}

static void test_animation(void)
{
    beam.model = &model;
    beam.pose = &pose;
    beam.motion = &source;
    beam.frame = 7.75F;
    beam.started = beam.animation = 1;
    beam.blend_motion = &blend;
    beam.overlay_motion = &overlay;
    enemy.flags = ENEMY_HIDDEN;
    animate_beam_task(&beam.task);
    enemy.flags = ENEMY_DEPARTED;
    animate_beam_task(&beam.task);
    assert(!steps && beam.started);
    enemy.flags = 0;
    expect_cleared = 1;
    animate_beam_task(&beam.task);
    assert(steps == 1 && copies == 1 && !mixes && !layers);
    expect_cleared = 0;
    beam.blend_motion = &blend;
    beam.blend_frame = 3;
    beam.blend = 0.25F;
    beam.overlay_motion = &overlay;
    beam.overlay_frame = 5;
    animate_beam_task(&beam.task);
    assert(steps == 2 && copies == 1 && mixes == 1 && layers == 1);
}

int main(void)
{
    beam.owner = &enemy;
    test_history();
    test_animation();
    return 0;
}
