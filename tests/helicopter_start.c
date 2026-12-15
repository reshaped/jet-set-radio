#include <assert.h>
#include <string.h>
#include "enemy/helicopter/helicopter.h"
#include "task/pool.h"

void helicopter_start(Helicopter *);

/* the yaw the aim_toward_vector stub reports */
#define AIMED_YAW 0x5678

static EnemyTask enemy;
static Helicopter helicopter;
static EnemyWaypoint points[2];
static int aimed;

void njSubVector(Vec3 *dst, Vec3 *src)
{
    assert(src == &enemy.position);
    dst->x -= src->x;
    dst->y -= src->y;
    dst->z -= src->z;
}

/* 0x8000 is ANGLE_HALF_TURN. delta runs from the first waypoint to the
 * second */
void aim_toward_vector(Angles *angles, Vec3 *delta, int limit)
{
    assert(angles == &enemy.rotation && limit == 0x8000);
    assert(delta->x == -7 && delta->y == 5 && delta->z == 14);
    angles->y = AIMED_YAW;
    ++aimed;
}

void clear_bytes(void *address, unsigned size)
{
    assert((address == helicopter.part_fade &&
            size == sizeof(helicopter.part_fade)) ||
           (address == helicopter.part_frame &&
            size == sizeof(helicopter.part_frame)));
    memset(address, 0, size);
}

int main(void)
{
    static Motion clips[2];
    static Motion *motions[] = {&clips[0], &clips[1]};
    static Hit hit;
    unsigned bits;
    int i;

    points[0].position = (Vec3){3, -2, 4};
    points[0].speed = 1.25F;
    points[1].position = (Vec3){-4, 3, 18};
    helicopter.enemy = &enemy;
    helicopter.motions = motions;
    helicopter.points = points;

    /* only WAYPOINT_LOCK_DIRECTION, WAYPOINT_DETAIL and WAYPOINT_AIM add to
     * the enemy's flags. WAYPOINT_REVERSE and bit 0x80 add nothing */
    for (bits = 0; bits < 8; ++bits) {
        unsigned expected = ENEMY_HIDDEN | ENEMY_WAIT_PATH;
        points[0].flags = WAYPOINT_REVERSE | 0x80;
        if (bits & 1) {
            points[0].flags |= WAYPOINT_LOCK_DIRECTION;
            expected |= HELICOPTER_LOCK_DIRECTION;
        }
        if (bits & 2) {
            points[0].flags |= WAYPOINT_DETAIL;
            expected |= HELICOPTER_ALLOW_DETAIL;
        }
        if (bits & 4) {
            points[0].flags |= WAYPOINT_AIM;
            expected |= HELICOPTER_ALLOW_AIM;
        }
        helicopter.phase = helicopter.ticks = helicopter.cooldown = 9;
        helicopter.index = helicopter.direction = -1;
        helicopter.action = helicopter.step = 3;
        helicopter.loop = helicopter.detail = motions[0];
        helicopter.loop_frame = 5;
        helicopter.tilt = 12;
        helicopter.hits = &hit;
        for (i = 0; i < 6; ++i) {
            helicopter.part_fade[i] = 0.5F;
        }
        for (i = 0; i < 3; ++i) {
            helicopter.part_frame[i] = 2;
        }
        enemy.flags = ~0U;
        aimed = 0;

        helicopter_start(&helicopter);

        assert(!helicopter.phase && !helicopter.ticks && !helicopter.cooldown);
        assert(helicopter.loop == motions[HELICOPTER_CLIP_LOOP] &&
               !helicopter.detail && !helicopter.loop_frame);
        assert(!helicopter.hits && enemy.speed == points[0].speed);
        assert(enemy.position.x == 3 && enemy.position.y == -2 &&
               enemy.position.z == 4);
        assert(helicopter.next_position.x == 3 &&
               helicopter.next_position.y == -2 &&
               helicopter.next_position.z == 4);
        assert(helicopter.index == 1 && helicopter.direction == 1);
        assert(enemy.target == &points[1].position && enemy.flags == expected);
        assert(aimed == 1 && helicopter.previous_yaw == AIMED_YAW &&
               helicopter.tilt == 0);
        assert(helicopter.action == HELICOPTER_WAIT_FOR_PATH &&
               helicopter.step == HELICOPTER_ANIM_MOVE);
        for (i = 0; i < 6; ++i) {
            assert(!helicopter.part_fade[i]);
        }
        for (i = 0; i < 3; ++i) {
            assert(!helicopter.part_frame[i]);
        }
    }
    return 0;
}
