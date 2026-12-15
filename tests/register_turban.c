#include <assert.h>
#include "enemy/turban/turban.h"
#include "player/player.h"

Vec3 turban_origin;
static Turban enemy;
static EnemyTask owner;
static Player player;
static Motion pose;
static Segment probe;
static CollisionBody capsule, spheres[6];
static Hit hit;
static int segments, depth, sample, registrations, refreshes;
static Vec3 translation;
static int translated;
static float distances[] = {49, 50, 69, 70, 100, 0};

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(segment == &probe && hits == &enemy.ground_hits && id == 1367 &&
           mask == 99);
    assert(start->x == ((owner.flags & 0x200) ? 11 : 1));
    assert(start->y == 5 && start->z == ((owner.flags & 0x200) ? -2 : 3));
    assert(end->x == 4 && end->y == 4 && end->z == 6);
    *hits = &hit;
    ++segments;
}

void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(frame == 0 && id == 1367 && !points);
    if (body == &capsule) {
        assert(!depth && motion == &pose && hits == &enemy.body_hits);
    } else {
        assert(depth == 1 && !motion && body == &spheres[sample]);
        assert(hits == &enemy.sphere_hits[sample] && !*hits);
        assert(distances[sample] < 50);
    }
    *hits = &hit;
    ++registrations;
}

void refresh_body_position(CollisionBody *body)
{
    if (body == &capsule) {
        assert(!depth && owner.distance >= 50 && owner.distance < 70);
    } else {
        assert(depth == 1 && body == &spheres[sample] &&
               !enemy.sphere_hits[sample]);
        assert(distances[sample] >= 50 && distances[sample] < 70);
    }
    ++refreshes;
}

int njPushMatrixEx(void)
{
    assert(!depth && sample < 6);
    translated = 0;
    ++depth;
    return 1;
}

void njTranslateEx(Vec3 *point)
{
    assert(depth == 1 && point == &enemy.trail[1 + 3 * sample]);
    translation = *point;
    translated = 1;
}

void transform_point(Vec3 *origin, Vec3 *position)
{
    assert(depth == 1 && translated && !origin->x && !origin->y && !origin->z);
    *position = translation;
}

float njDistanceP2P(Vec3 *from, Vec3 *to)
{
    assert(depth == 1 && from == &player.position && to->x == 1 + 3 * sample);
    return distances[sample];
}

int njPopMatrixEx(void)
{
    assert(depth == 1);
    --depth;
    ++sample;
    return 1;
}

int main(void)
{
    int i;

    enemy.task.id = 1367;
    enemy.owner = &owner;
    owner.player = &player;
    owner.position = (Vec3){1, 2, 3};
    enemy.position = (Vec3){4, 5, 6};
    enemy.normal = (Vec3){2, 0, -1};
    enemy.segment = &probe;
    enemy.capsule = &capsule;
    enemy.pose = &pose;
    enemy.trail_length = 19;
    for (i = 0; i < 6; ++i) {
        enemy.spheres[i] = &spheres[i];
        enemy.sphere_hits[i] = &hit;
        enemy.trail[1 + 3 * i].x = 1 + 3 * i;
    }

    enemy.ground_hits = enemy.body_hits = &hit;
    owner.distance = 70;
    enemy.state = 6;
    register_turban_collision(&enemy);
    assert(!enemy.ground_hits && !enemy.body_hits);
    assert(!segments && !registrations && !refreshes && !sample);

    owner.flags = 0x280;
    owner.distance = 49;
    enemy.state = 7;
    register_turban_collision(&enemy);
    assert(segments == 1 && enemy.ground_hits == &hit &&
           enemy.body_hits == &hit);
    assert(registrations == 3 && refreshes == 2 && sample == 6 && !depth);
    for (i = 0; i < 6; ++i) {
        assert(enemy.sphere_hits[i] == (distances[i] < 50 ? &hit : 0));
    }

    owner.flags = 0;
    owner.speed = 1;
    owner.distance = 50;
    enemy.state = 10;
    register_turban_collision(&enemy);
    assert(segments == 2 && !enemy.body_hits && refreshes == 3 && sample == 6);

    owner.speed = 0;
    owner.vertical_speed = -1;
    owner.distance = 75;
    enemy.state = 9;
    enemy.trail_length = 4;
    sample = 0;
    register_turban_collision(&enemy);
    assert(segments == 3 && registrations == 4 && refreshes == 3 &&
           sample == 1 && !depth);
    return 0;
}
