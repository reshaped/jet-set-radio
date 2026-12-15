#include <assert.h>
#include "enemy/onishima/onishima.h"
#include "enemy/enemy_shared_effect.h"

static Player player;
static EnemyEffect effect;
static Onishima member;
static EnemyTask owner;
static Segment segment;
static CollisionBody sphere, capsule;
static Hit hit;
static Motion motion;
static Model model;
static Vec3 target_position;
static JointPoints target;
JointPoints *onishima_joint_target = &target;
Angles enemy_shared_initial_angles = {1, 2, 3};

static int randoms, probes, capsules, spheres, matrices;
static int capsule_refreshes, sphere_refreshes, translations;

/* the first draw, half of 32768, makes the radius 10. the second, a
 * quarter, makes the yaw a quarter turn */
int rand(void)
{
    assert(randoms < 2);
    return randoms++ ? 8192 : 16384;
}

Task *find_task(int id)
{
    assert(randoms == 1 && id == TASK_PLAYER);
    return &player.task;
}

void angles_to_vector(Angles *a, Vec3 *v)
{
    assert(a->x == 1 && a->y == 16384 && a->z == 3);
    *v = (Vec3){0.5F, 0, -1};
}

void register_segment(Segment *s, Vec3 *start, Vec3 *end, Hit **hits, int id,
                      int mask)
{
    assert(s == &segment);
    if (mask == 3) {
        assert(id == 125 && hits == &effect.line_hit);
        assert(start->x == 15 && start->y == 15 && start->z == 20);
        assert(end->x == 15 && end->y == 5 && end->z == 20);
    } else {
        assert(id == 126 && mask == 99 && hits == &member.hits);
        assert(start->x == ((owner.flags & ENEMY_OBSTACLE) ? 11 : 1));
        assert(start->y == 5 &&
               start->z == ((owner.flags & ENEMY_OBSTACLE) ? -2 : 3));
        assert(end->x == 4 && end->y == 4 && end->z == 6);
    }
    *hits = &hit;
    ++probes;
}

int njPushMatrixEx(void)
{
    assert(!matrices);
    ++matrices;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(matrices);
    --matrices;
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    assert(matrices && !m);
}
void njTranslateEx(Vec3 *v)
{
    assert(matrices && v == &target_position);
    ++translations;
}

int motion_points(Model *m, Motion *clip, float frame, JointPoints **points)
{
    assert(m == &model && clip == &motion && !frame &&
           points == &onishima_joint_target);
    target.dst = &target_position;
    return 0;
}

void register_body_motion(CollisionBody *body, Motion *clip, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(!frame && !points && id == 126);
    if (body == &capsule) {
        assert(!matrices && clip == &motion && hits == &member.body_hits);
        *hits = &hit;
        ++capsules;
    } else {
        assert(matrices && body == &sphere && !clip && !hits);
        assert(translations == spheres + 1);
        ++spheres;
    }
}

void refresh_body_position(CollisionBody *b)
{
    if (b == &capsule) {
        ++capsule_refreshes;
    } else {
        assert(b == &sphere);
        ++sphere_refreshes;
    }
}

int main(void)
{
    effect.task.id = 125;
    effect.segment = &segment;
    player.effect_position = (Vec3){10, 20, 30};
    probe_enemy_effect_ground(&effect.task);
    assert(randoms == 2 && probes == 1 && effect.line_hit == &hit);
    assert(enemy_shared_initial_angles.y == 2);

    member.owner = &owner;
    member.task.id = 126;
    member.segment = &segment;
    member.model = &model;
    member.motion = &motion;
    member.sphere = &sphere;
    member.capsule = &capsule;
    member.hits = member.body_hits = &hit;
    owner.position = (Vec3){1, 2, 3};
    member.next_position = (Vec3){4, 5, 6};
    member.normal = (Vec3){2, 6, -1};

    owner.distance = 70;
    register_onishima_collision(&member.task);
    assert(!member.hits && !member.body_hits && probes == 1);
    assert(!capsule_refreshes && !sphere_refreshes);
    owner.distance = 50;
    owner.speed = 1;
    register_onishima_collision(&member.task);
    assert(probes == 2 && !capsules && !spheres);
    assert(capsule_refreshes == 1 && sphere_refreshes == 1);
    owner.distance = 49;
    owner.speed = 0;
    owner.vertical_speed = 1;
    register_onishima_collision(&member.task);
    assert(probes == 3 && capsules == 1 && !spheres);
    assert(capsule_refreshes == 1 && sphere_refreshes == 2);
    owner.vertical_speed = 0;
    /* the obstacle moves the probe's start out by five times the push, and
     * the attack registers the sphere */
    owner.flags = ENEMY_OBSTACLE | ENEMY_AIRBORNE | ENEMY_ATTACK_REQUEST;
    register_onishima_collision(&member.task);
    assert(probes == 4 && capsules == 2 && spheres == 1 && !matrices);
    assert(capsule_refreshes == 1 && sphere_refreshes == 2);
    assert(member.hits == &hit && member.body_hits == &hit);
    return 0;
}
