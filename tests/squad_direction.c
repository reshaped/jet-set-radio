#include <assert.h>
#include <math.h>
#include "player/player.h"
#include "enemy/squad/squad_member.h"
#include "stages/group.h"
#ifdef NONMATCHING
#include "enemy/tank/group.h"
#endif

static Player player;
static EnemyTask owner;
static EnemyWaypoint route[6];
static SquadGroup group;
static Vec3 *measured[8];
static unsigned calls;

float njDistanceP2P(Vec3 *a, Vec3 *b)
{
    assert(a == &player.position && calls < 8);
    measured[calls++] = b;
    return fabsf(a->x - b->x);
}

static void check(int from, int nearest, int step, int expected)
{
    group.route_step = step;
    group.previous_waypoint = from;
    player.position = route[nearest].position;
    calls = 0;
    choose_squad_direction(&group.task);
    assert(group.previous_route_step == step && group.route_step == expected);
    assert(group.previous_waypoint == from);
}

#ifdef NONMATCHING
int squad_player_in_range(Task *task)
{
    return 0;
}

static void test_reverse_wrap(void)
{
    SquadMovement movement = {.deceleration = 0.5F};

    group.movement = &movement;
    group.state = 6;
    group.waypoint = 0;
    group.route_step = -1;
    route[5].flags = WAYPOINT_SKIP;
    route[4].speed = 3;
    owner.speed = 2;
    choose_squad_waypoint(&group.task);
    assert(group.waypoint == 4 && owner.target == &route[4].position);
    assert(group.braking_ticks == 1);
}
#endif

int main(void)
{
    int i;
    owner.player = &player;
    group.owner = &owner;
    group.data = route;
    group.count = 6;
    for (i = 0; i < 6; ++i) {
        route[i].position.x = i * 10;
        route[i].distance = 10;
    }

    check(5, 1, -1, 1);
    check(1, 5, 1, -1);
    /* the routes tie in length and in steps, and forward wins the tie */
    check(2, 5, -1, 1);
    route[0].distance = 100;
    /* the shorter route wins though it passes more waypoints */
    check(5, 1, 1, -1);

    /* the nearest scan and both walks pass over a waypoint with WAYPOINT_STOP
     * or WAYPOINT_SKIP */
    route[0].flags = WAYPOINT_STOP;
    route[2].flags = WAYPOINT_SKIP;
    check(5, 1, -1, 1);
    assert(calls == 4 && measured[0] == &route[1].position &&
           measured[1] == &route[3].position);

#ifdef NONMATCHING
    /* from the nearest waypoint itself, the port measures both neighbors. a
     * tie keeps the step, or starts forward from none */
    check(1, 1, -1, 1);
    assert(calls == 6 && measured[4] == &route[3].position &&
           measured[5] == &route[5].position);
    check(4, 4, 0, 1);
    check(4, 4, -1, -1);
    check(5, 5, 1, -1);
    {
        TankGroup other = {.owner = &owner,
                           .waypoint = 5,
                           .count = 6,
                           .data = route,
                           .route_step = 1};
        calls = 0;
        assert(choose_tank_direction(&other.task));
        assert(other.route_step == -1);
    }
    test_reverse_wrap();
#else
    /* from the nearest waypoint itself, the original measures the forward
     * neighbor for both directions. the tie keeps the step */
    check(1, 1, -1, -1);
    assert(calls == 6 && measured[4] == &route[3].position &&
           measured[5] == measured[4]);
    check(1, 1, 1, 1);
#endif
    return 0;
}
