#include <assert.h>
#include "enemy/tank/tank.h"

/* check_tank_contacts compares the tank's distance with < against each
 * range. past UPDATE_RANGE, only the four probes run */
#define REGISTER_RANGE 50
#define UPDATE_RANGE 70

static Tank enemy;
static Hit hit;
static Segment segments[4];
static Motion pose;
static CollisionGroup group;
static CollisionBody body;
static int refreshes, groups, bodies, updates, probes;

void refresh_body_position(CollisionBody *object)
{
    assert(object == &body);
    ++refreshes;
}

void register_collision_motion(CollisionGroup *object, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points)
{
    assert(object == &group && motion == &pose && !frame && !points);
    assert(hits == &enemy.hits && id == 52);
    ++groups;
}

void register_body_motion(CollisionBody *object, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(object == &body && motion == &pose && !frame && !points);
    assert(hits == &enemy.hits && id == 52);
    ++bodies;
    *hits = &hit;
}

void update_collision_motion(CollisionGroup *object, Motion *motion,
                             float frame, Vec3 *points)
{
    assert(object == &group && motion == &pose && !frame && !points);
    ++updates;
}

void register_segment(Segment *object, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    int i = probes % 4;
    assert(object == &segments[i] && hits == &enemy.segment_hits[i]);
    assert(id == 52 && mask == 3);
    assert(start->x == i + 1 && start->y == i + 8 && start->z == 10);
    assert(end->x == i + 1 && end->y == i - 2 && end->z == 10);
    *hits = &hit;
    ++probes;
}

int main(void)
{
    /* each skip_flags entry skips every contact */
    static const unsigned skip_flags[] = {
        ENEMY_WAIT_PATH, ENEMY_DEPARTED, ENEMY_HIDDEN,
        ENEMY_WAIT_PATH | ENEMY_DEPARTED | ENEMY_HIDDEN};
    int i;
    enemy.task.id = 52;
    enemy.pose = &pose;
    enemy.body = &body;
    enemy.collision = &group;
    for (i = 0; i < 4; ++i) {
        enemy.corners[i] = (Vec3){i + 1, i, 10};
        enemy.segments[i] = &segments[i];
    }
    enemy.hits = &hit;
    for (i = 0; i < 4; ++i) {
        enemy.point.flags = skip_flags[i];
        check_tank_contacts(&enemy);
        assert(enemy.hits == &hit && !probes && !groups && !refreshes &&
               !bodies && !updates);
    }
    enemy.point.flags = 0;
    check_tank_contacts(&enemy);
    assert(!enemy.hits && !probes && groups == 1 && refreshes == 1);
    enemy.point.speed = 1;
    check_tank_contacts(&enemy);
    assert(enemy.hits == &hit && probes == 4 && bodies == 1 && updates == 1);
    enemy.point.distance = REGISTER_RANGE;
    check_tank_contacts(&enemy);
    assert(!enemy.hits && probes == 8 && refreshes == 2 && updates == 2);
    enemy.point.distance = UPDATE_RANGE;
    enemy.hits = &hit;
    check_tank_contacts(&enemy);
    assert(!enemy.hits && probes == 12 && refreshes == 2 && updates == 2);
    /* a moving tank inside REGISTER_RANGE registers its body and updates its
     * collision */
    enemy.point.distance = 49.99F;
    enemy.point.speed = -1.0F;
    check_tank_contacts(&enemy);
    assert(enemy.hits == &hit && probes == 16 && bodies == 2 && updates == 3);
    for (i = 0; i < 4; ++i) {
        assert(enemy.segment_hits[i] == &hit);
        assert(enemy.corners[i].y == i);
    }
    return 0;
}
