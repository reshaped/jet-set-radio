#include <assert.h>
#include <stddef.h>
#include "enemy/guard/enemy_guard.h"
#include "enemy/helicopter/helicopter.h"
#include "enemy/tank/part.h"

static Model near_model, far_model;
Model *tank_part_models[1] = {&near_model};
Model *tank_part_lod_model = &far_model;
TextureList *tank_part_texture;
Model *enemy_shared_model_b;

static int moves;

float move_guard_to_target(Task *task)
{
    ++moves;
    return 0;
}

static void test_guard_resume(void)
{
    EnemyMovement movement = {.timeout = 3, .wait_ticks = 1};
    ChainPoint member = {0};
    EnemyTask enemy = {.chain = &member, .timer = 2};
    SquadTask squad = {
        .movement = &movement, .enemy = &enemy, .state = GUARD_APPROACH};

    pause_guard_on_timeout(&squad.task);
    assert(squad.state == GUARD_APPROACH && !member.flags);
    ++enemy.timer;
    pause_guard_on_timeout(&squad.task);
    assert(squad.state == GUARD_PAUSE && squad.previous == GUARD_APPROACH);
    assert(!enemy.timer && (member.flags & SQUAD_TIMED_BRAKE));
    enemy_guard_pause(&squad.task);
    assert(moves == 1 && squad.state == GUARD_PAUSE);
    assert(enemy.flags & SQUAD_TIMED_BRAKE);
    enemy_guard_pause(&squad.task);
    assert(moves == 2 && squad.state == GUARD_APPROACH);
    assert(!enemy.timer && !(enemy.flags & SQUAD_TIMED_BRAKE));
}

static void test_route(void)
{
    EnemyWaypoint points[3] = {
        {.flags = WAYPOINT_STOP}, {.flags = WAYPOINT_SKIP}, {.speed = 2.0F}};
    HelicopterMovement movement = {.speed_step = 0.5F};
    EnemyTask enemy = {.speed = 4.0F};
    Helicopter actor = {.points = points,
                        .point_count = 3,
                        .movement = &movement,
                        .enemy = &enemy,
                        .index = 2,
                        .direction = 1};

    /* a route needs at least two points and a usable destination.
     * ENEMY_ROCKET, ENEMY_TANK and ENEMY_ROCKET_ALT need one to
     * ROUTE_FORMATIONS members in the first point. other types, such as
     * ENEMY_HELICOPTER, take at most ROUTE_POINT_LIMIT points. only ENEMY_TANK
     * may take a stop as its destination */
    assert(!valid_enemy_route(ENEMY_HELICOPTER, NULL, 3));
    assert(!valid_enemy_route(ENEMY_HELICOPTER, points, 1));
    assert(!valid_enemy_route(ENEMY_HELICOPTER, points, 2));
    assert(valid_enemy_route(ENEMY_HELICOPTER, points, 3));
    assert(!valid_enemy_route(ENEMY_HELICOPTER, points, ROUTE_POINT_LIMIT + 1));
    assert(!valid_enemy_route(ENEMY_ROCKET, points, 3));
    points[0].member_count = ROUTE_FORMATIONS;
    assert(valid_enemy_route(ENEMY_ROCKET, points, 3));
    assert(!valid_enemy_route(ENEMY_ROCKET, points, 2));
    assert(valid_enemy_route(ENEMY_TANK, points, 2));
    points[0].member_count = ROUTE_FORMATIONS + 1;
    assert(!valid_enemy_route(ENEMY_TANK, points, 3));

    next_helicopter_stop(&actor);
    assert(actor.index == 0 && enemy.target == &points[0].position);
    /* braking takes the ticks needed to slow to the destination's speed,
     * plus one. the port brakes for one tick when the actor is already
     * slower or the step is 0 */
    actor.index = 2;
    set_helicopter_braking(&actor);
    assert(actor.brake_ticks == 5 && actor.brake_distance == 13.75F);
    enemy.speed = 1;
    set_helicopter_braking(&actor);
    assert(actor.brake_ticks == 1);
    enemy.speed = 4;
    movement.speed_step = 0;
    set_helicopter_braking(&actor);
    assert(actor.brake_ticks == 1);
}

int main(void)
{
    TankPart part = {0};

    init_tank_part(&part.task);
    assert(part.model == &near_model && part.lod_model == &far_model);
    test_guard_resume();
    test_route();
    return 0;
}
