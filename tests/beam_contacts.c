#include <assert.h>
#include "enemy/enemy_history_effect.h"
#include "task/draw.h"

void beam_fire(Task *task);

int enemy_marker_requested, enemy_marker_animation_requested;
unsigned enemy_history_index;
Vec3 enemy_player_history[PLAYER_HISTORY];
CapsuleBounds enemy_beam_segment;

static BeamTask beam;
static EnemyTask owner;
static Motion pose;
static CollisionBody body, ray;
static CollisionGroup group;
static Hit hit;
static Segment segment;
static int effects, probes, bodies, groups, matrices, rays;

static void check_point(Vec3 v, float x, float y, float z)
{
    assert(v.x == x && v.y == y && v.z == z);
}

void create_enemy_beam_effect(Vec3 *position, Vec3 *target, int mode,
                              unsigned type, int *result)
{
    assert(position == &beam.origin && type == 30 && result == 0);
    assert(beam.state == SNIPER_WAIT_FOR_RESET &&
           beam.animation == SNIPER_ANIM_FIRE);
    if (effects == 0) {
        assert(enemy_marker_animation_requested && mode == BEAM_HIT &&
               target == &enemy_player_history[17]);
        assert(owner.flags ==
                   (SNIPER_AIM_STARTED | SNIPER_LOCKED | ENEMY_WAIT_PATH) &&
               beam.history_index == 0);
    } else {
        assert(enemy_marker_requested && mode == BEAM_GROUND &&
               target == &enemy_player_history[1]);
        assert(owner.flags == ENEMY_WAIT_PATH && beam.history_index == 1);
    }
    ++effects;
}

void register_segment(Segment *object, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(object == &segment && hits == &beam.hits && id == 81 && mask == 99);
    check_point(*start, 1, 5, 3);
    check_point(*end, 4, 4, 6);
    ++probes;
}

void register_body_motion(CollisionBody *object, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(frame == 0 && id == 81 && !points);
    if (object == &body) {
        assert(motion == &pose && hits == &beam.hits && !matrices);
        ++bodies;
    } else {
        assert(object == &ray && !motion && hits == &beam.beam_hits &&
               matrices == 2);
        check_point(enemy_beam_segment.a, 7, 8, 9);
        if (rays == 0) {
            check_point(enemy_beam_segment.b, 11, 12, 13);
        } else {
            check_point(enemy_beam_segment.b, 14, 15, 16);
        }
        ++rays;
    }
}

void register_collision_motion(CollisionGroup *object, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points)
{
    assert(object == &group && motion == &pose && frame == 0);
    assert(hits == &beam.hits && id == 81 && !points);
    ++groups;
}

int njPushMatrixEx(void)
{
    assert(!matrices);
    matrices = 1;
    return 1;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(matrices == 1 && !matrix);
    matrices = 2;
}

int njPopMatrixEx(void)
{
    assert(matrices == 2 && rays > 0);
    matrices = 0;
    return 1;
}

int main(void)
{
    Task *task = &beam.task;
    task->id = 81;
    beam.owner = &owner;
    owner.type = 30;
    /* ENEMY_WAIT_PATH is a flag beam_fire must keep */
    owner.flags = SNIPER_AIM_STARTED | SNIPER_LOCKED | ENEMY_WAIT_PATH;
    enemy_history_index = 17;
    beam.history_index = PLAYER_HISTORY - 1;
    beam_fire(task);
    assert(owner.flags == ENEMY_WAIT_PATH && !enemy_marker_requested);
    enemy_marker_animation_requested = 0;
    beam_fire(task);
    assert(effects == 2 && !enemy_marker_animation_requested);

    beam.body = &body;
    beam.beam = &ray;
    beam.group = &group;
    beam.segment = &segment;
    beam.pose = &pose;
    owner.flags = ENEMY_HIDDEN;
    beam.hits = &hit;
    register_beam_task(task);
    assert(!beam.hits);
    owner.flags = SNIPER_CULLED;
    beam.hits = &hit;
    register_beam_task(task);
    assert(!beam.hits && !bodies && !probes && !groups);
    owner.flags = 0;
    register_beam_task(task);
    assert(bodies == 1 && !groups && !probes);
    beam.variant = 1;
    register_beam_task(task);
    assert(bodies == 1 && groups == 1 && !probes);
    owner.position = (Vec3){1, 2, 3};
    beam.next_position = (Vec3){4, 5, 6};
    beam.state = SNIPER_MOVE_RETREAT;
    register_beam_task(task);
    assert(probes == 1 && bodies == 1 && groups == 1);
    assert(owner.position.y == 2 && beam.next_position.y == 5);

    beam.origin = (Vec3){7, 8, 9};
    enemy_player_history[1] = (Vec3){11, 12, 13};
    enemy_player_history[17] = (Vec3){14, 15, 16};
    update_beam_segment(task);
    owner.flags = SNIPER_LOCKED;
    update_beam_segment(task);
    assert(!matrices && rays == 2);
    return 0;
}
