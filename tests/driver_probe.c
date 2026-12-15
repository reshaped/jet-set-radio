#include <assert.h>
#include "enemy/patrol_car/patrol_car.h"
#include "enemy/police_bike/police_bike.h"
#include "enemy/sedan/sedan.h"
#include "collision/query.h"

static VehicleDriver driver;
static DRIVER_TYPE vehicle;
static EnemyTask enemy;
static Hit hit;
static Segment probe;
static int calls;

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(segment == &probe && id == 27 && mask == 3);
    assert(hits == &vehicle.contacts[0].hits);
    assert(start != &enemy.position && end != &driver.next_position);
    if (enemy.flags & ENEMY_OBSTACLE) {
        assert(start->x == 4 && start->y == 8 && start->z == -4);
        assert(end->x == -3 && end->y == 4 && end->z == 7);
    } else {
        assert(start->x == 1 && start->y == 5 && start->z == 5);
        assert(end->x == -2 && end->y == 5 && end->z == 4);
    }
    *hits = &hit;
    ++calls;
}

static void run(unsigned flags, float speed, float vertical, int probed)
{
    enemy.flags = flags;
    enemy.speed = speed;
    enemy.vertical_speed = vertical;
    vehicle.contacts[0].hits = probed ? 0 : &hit;
    calls = 0;
    PROBE(&driver.task);
    assert(calls == probed);
    assert(vehicle.contacts[0].hits == (probed ? &hit : 0));
    assert(enemy.position.y == 2 && driver.next_position.y == 6);
}

int main(void)
{
    driver.task.id = 27;
    driver.vehicle = &vehicle.task;
    driver.enemy = &enemy;
    driver.next_position = (Vec3){-2, 6, 4};
    driver.normal = (Vec3){1, 2, -3};
    enemy.position = (Vec3){1, 2, 5};
    vehicle.contacts[0].segment = &probe;
    run(0, 0, 0, 0);
    run(ENEMY_OBSTACLE, 0, 0, 0);
    run(ENEMY_AIRBORNE, 0, 0, 1);
    run(0, -1, 0, 1);
    run(0, 0, 1, 1);
    run(ENEMY_OBSTACLE, 1, 0, 1);
    run(ENEMY_AIRBORNE | ENEMY_OBSTACLE, 0, 0, 1);
    return 0;
}
