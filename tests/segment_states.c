#include "collision/contact.h"
#include <assert.h>
#include "enemy/squad/member_effect.h"
#undef EFFECT
#include "enemy/enemy_shared_effect.h"
#include "enemy/helicopter/effect.h"

void member_effect_arc(Task *);
void enemy_shared_effect_aim(Task *);
void helicopter_effect_flight(Task *);

static MemberEffect member;
static EnemyEffect shared;
static HelicopterEffect homing;
static Segment line;
static Hit hit;
static SegmentHit point;
static int queries, aims, removed, steps;
static Vec3 from, to;
static Hit **owner;

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(segment == &line && id == 12 && mask == 3);
    ++queries;
    from = *start;
    to = *end;
    owner = hits;
}

void aim_toward_vector(Angles *angles, Vec3 *delta, int limit)
{
    assert(delta->x == 2 && delta->y == 3 && delta->z == 4);
    assert(angles && limit == 0x8000);
    ++aims;
}

void advance_member_effect(Task *task)
{
    assert(task == &member.task);
    member.position.x += 1;
}

void steer_helicopter_effect(HelicopterEffect *effect)
{
    assert(effect == &homing);
    homing.position.z += 1;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(motion == homing.motion && frame == &homing.frame);
    assert(speed == 1 && !clamp);
    ++steps;
    return 0;
}

void delete_task(Task *task)
{
    assert(task == &homing.task);
    ++removed;
}

static void test_member(void)
{
    member.task.id = 12;
    member.segment = &line;
    member.arc_ticks = 2 * GAME_TICKS_PER_SECOND;
    member.vertical_speed = 3;
    member_effect_arc(&member.task);
    assert(queries == 1 && owner == &member.hits);
    assert(from.x == 0 && from.y == 0 && to.x == 1 && to.y == 3);
    assert(member.vertical_speed == 2 &&
           member.arc_ticks == 2 * GAME_TICKS_PER_SECOND + 1 &&
           member.state == 0);
    member_effect_arc(&member.task);
    assert(member.state == 4 &&
           member.arc_ticks == 2 * GAME_TICKS_PER_SECOND + 2 && queries == 2);
    member.hits = &hit;
    member_effect_arc(&member.task);
    assert(member.position.y == 10 && member.state == 2 && queries == 2);
}

static void test_shared(void)
{
    queries = 0;
    shared.segment = &line;
    shared.task.id = 12;
    shared.position = (Vec3){1, 2, 3};
    shared.target = (Vec3){3, 5, 7};
    enemy_shared_effect_aim(&shared.task);
    assert(aims == 1 && queries == 1 && owner == &shared.line_hit);
    assert(from.y == 2 && to.y == 5 && shared.state == 1);
}

static void test_homing(void)
{
    queries = 0;
    homing.segment = &line;
    homing.task.id = 12;
    homing.timer = 10 * GAME_TICKS_PER_SECOND;
    helicopter_effect_flight(&homing.task);
    assert(homing.timer == 10 * GAME_TICKS_PER_SECOND + 1 && !removed &&
           homing.scroll == 0.875F);
    assert(queries == 1 && owner == &homing.hits && from.z == 0 && to.z == 1);
    helicopter_effect_flight(&homing.task);
    assert(removed == 1 && queries == 2);
    homing.body_hits = &hit;
    helicopter_effect_flight(&homing.task);
    assert(homing.state == 2 && homing.position.z == 2);
    homing.hits = &hit;
    helicopter_effect_flight(&homing.task);
    assert(homing.position.y == 10 && homing.state == 2);
    assert(steps == 4 && queries == 2 && removed == 1);
}

int main(void)
{
    hit.data = &point;
    point.point.y = 10;
    test_member();
    test_shared();
    test_homing();
    return 0;
}
