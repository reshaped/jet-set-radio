#include <assert.h>
#include "enemy/squad/enemy_member.h"
#include "collision/body_model.h"
#include "task/draw.h"

static EnemyMember member;
static CollisionBody normal, alternate, extra;
static CollisionGroup group;
static Model model;
static Motion motion;
static Vec3 joint;
static JointPoints target = {9, 1, 0, &joint};
JointPoints *enemy_joint_targets = &target;

static Segment center, probes[3];
static Hit old_hit, new_hit;
static CollisionBody *active, *refreshed[3];
static int refresh_count, groups, segments, joint_phase;

static void same_point(Vec3 a, Vec3 b)
{
    assert(a.x == b.x && a.y == b.y && a.z == b.z);
}

void refresh_body_position(CollisionBody *body)
{
    assert(refresh_count < 3 && body);
    refreshed[refresh_count++] = body;
}

void register_collision_motion(CollisionGroup *shape, Motion *pose, float frame,
                               Hit **hits, int id, Vec3 *points)
{
    assert(shape == &group && pose == &motion && !frame && !points);
    assert(!groups && !refresh_count && hits == &member.collision_hits &&
           id == 315);
    *hits = &new_hit;
    ++groups;
}

int motion_points(Model *object, Motion *pose, float frame,
                  JointPoints **targets)
{
    assert(!joint_phase && object == &model && pose == &motion && !frame);
    assert(targets == &enemy_joint_targets);
    joint_phase = 1;
    return 1;
}

int njPushMatrixEx(void)
{
    assert(joint_phase == 1);
    joint_phase = 2;
    return 1;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(joint_phase == 2 && !matrix);
    joint_phase = 3;
}

void njTranslateEx(Vec3 *position)
{
    assert(joint_phase == 3 && position == &joint);
    joint_phase = 4;
}

void register_body_motion(CollisionBody *body, Motion *pose, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(id == 315 && !frame && !points);
    if (body == &extra) {
        assert(joint_phase == 4 && !pose && !hits);
        joint_phase = 5;
    } else {
        assert(!active && !refresh_count && pose == &motion &&
               hits == &member.body_hits);
        *hits = &new_hit;
        active = body;
    }
}

int njPopMatrixEx(void)
{
    assert(joint_phase == 5);
    joint_phase = 6;
    return 1;
}

void register_segment(Segment *line, Vec3 *start, Vec3 *end, Hit **hits, int id,
                      int mask)
{
    assert(id == 315 && mask == 99 && segments < 4);
    if (!segments) {
        assert(line == &center && hits == &member.hits);
    } else {
        assert(line == &probes[segments - 1]);
        assert(hits == &member.probe_hits[segments - 1]);
    }
    line->start = *start;
    line->end = *end;
    *hits = &new_hit;
    ++segments;
}

static void reset(unsigned flags, float distance)
{
    int i;

    member = (EnemyMember){0};
    member.task.id = 315;
    member.point.flags = flags;
    member.point.distance = distance;
    member.point.position = (Vec3){11, 7, -4};
    member.next_position = (Vec3){14, 10, -7};
    member.motion = &motion;
    member.model = &model;
    member.body = &normal;
    member.alternate = &alternate;
    member.extra = &extra;
    member.collision = &group;
    member.segment = &center;
    member.hits = member.body_hits = member.collision_hits = &old_hit;
    for (i = 0; i < 3; ++i) {
        member.probe_speed[i] = i + 1;
        member.probe[i] = &probes[i];
        member.probe_hits[i] = &old_hit;
        member.probe_position[i] = (Vec3){i, 20 + i, 5 - i};
    }
    refresh_count = groups = segments = joint_phase = 0;
    active = 0;
}

static void disabled(unsigned bit)
{
    reset(bit | MEMBER_RECOVERING | MEMBER_ATTACHED, 10);
    register_member_collision(&member.task);
    assert(!member.hits && !member.body_hits &&
           member.collision_hits == &old_hit);
    assert(!active && !refresh_count && !segments && !groups && !joint_phase);
}

static void check_probe(Segment *s, Vec3 position)
{
    position.y += 2;
    same_point(s->start, position);
    position.y -= 3;
    same_point(s->end, position);
}

static void group_probes(void)
{
    int i;

    reset(MEMBER_ATTACHED, 100);
    register_member_collision(&member.task);
    assert(groups == 1 && !active && !member.body_hits);
    assert(member.collision_hits == &new_hit && member.hits == &new_hit);
    assert(refresh_count == 3 && refreshed[0] == &normal &&
           refreshed[1] == &alternate);
    assert(refreshed[2] == &extra && segments == 4);
    check_probe(&center, member.point.position);
    for (i = 0; i < 3; ++i) {
        assert(member.probe_hits[i] == &new_hit);
        check_probe(&probes[i], member.probe_position[i]);
    }

    reset(MEMBER_RECOVERING, 10);
    member.collision = 0;
    member.extra = 0;
    register_member_collision(&member.task);
    assert(!groups && !active && !segments && !member.hits &&
           !member.body_hits);
    assert(refresh_count == 2 && member.collision_hits == &old_hit);
}

static void check_path(float end_height)
{
    assert(segments == 1 && member.hits == &new_hit);
    same_point(center.start, (Vec3){11, 10, -4});
    same_point(center.end, (Vec3){14, end_height, -7});
}

static void near_bodies(void)
{
    int i;

    /* register_member_collision's test, state != MEMBER_HIT_FORWARD ||
     * state != MEMBER_HIT_REVERSE, is always true. the member still
     * registers its body in MEMBER_HIT_FORWARD */
    reset(0, 49.5F);
    member.state = MEMBER_HIT_FORWARD;
    member.point.speed = -2;
    register_member_collision(&member.task);
    assert(active == &normal && member.body_hits == &new_hit && !groups);
    assert(refresh_count == 2 && refreshed[0] == &alternate &&
           refreshed[1] == &extra);
    assert(!joint_phase);
    for (i = 0; i < 3; ++i) {
        assert(member.probe_speed[i] == i + 1);
    }
    check_path(9);

    reset(MEMBER_CLOSE_TO_PLAYER | ENEMY_ATTACK_REQUEST, 20);
    member.state = MEMBER_HIT_REVERSE;
    member.vertical_speed = 1;
    register_member_collision(&member.task);
    assert(active == &alternate && member.body_hits == &new_hit && !groups);
    assert(refresh_count == 1 && refreshed[0] == &normal && joint_phase == 6);
    for (i = 0; i < 3; ++i) {
        assert(!member.probe_speed[i]);
    }
    check_path(10);

    reset(MEMBER_CLOSE_TO_PLAYER, 0);
    member.extra = 0;
    register_member_collision(&member.task);
    assert(active == &normal && refresh_count == 1 && !joint_phase);
    assert(!segments && !member.hits);
}

static void distance_limits(void)
{
    reset(0, 50);
    register_member_collision(&member.task);
    assert(!active && !groups && !segments && !member.body_hits &&
           !member.hits);
    assert(refresh_count == 2 && refreshed[0] == &normal &&
           refreshed[1] == &alternate);

    reset(ENEMY_AIRBORNE, 70);
    register_member_collision(&member.task);
    assert(!active && !groups && !refresh_count && !member.body_hits);
    check_path(9);
}

int main(void)
{
    disabled(ENEMY_HIDDEN);
    disabled(MEMBER_GRABBING);
    group_probes();
    near_bodies();
    distance_limits();
    return 0;
}
