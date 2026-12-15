#include <assert.h>
#include <math.h>
#include "enemy/patrol_car/patrol_car.h"
#include "enemy/police_bike/police_bike.h"
#include "enemy/sedan/sedan.h"
#include "motion/aim.h"
#include "motion/math.h"

static int calls;

float game_sqrt(float x)
{
    return sqrtf(x);
}

void aim_toward_vector(Angles *angles, Vec3 *delta, int limit)
{
    assert(delta->x == 0 && delta->y == 0 && delta->z == 8);
    assert(limit == 0x8000);
    *angles = (Angles){0};
}

static void steer(VehicleDriver *driver)
{
    driver->next_position.z += driver->enemy->speed;
}

static void brake_or_drive(PatrolCar *vehicle)
{
    assert(vehicle->driver->action == 13);
    ++calls;
}

PatrolCarState patrol_car_actions[PATROL_CAR_ACTION_COUNT] = {
    [13] = brake_or_drive};
PoliceBikeState police_bike_actions[POLICE_BIKE_ACTION_COUNT];
SedanState sedan_actions[SEDAN_ACTION_COUNT];

int main(void)
{
    VehicleWaypoint points[] = {{{1, 2, 3}, 1, 4}, {{1, 2, 11}, 2, 8}};
    EnemyDrive drive = {.acceleration = 1, .deceleration = 1};
    EnemyTask enemy = {0};
    VehicleDriver driver = {.enemy = &enemy, .points = points, .drive = &drive};
    PatrolCar patrol_car = {.driver = &driver};
    PoliceBike police_bike = {.driver = &driver};
    Sedan sedan = {.driver = &driver};

    init_vehicle_driver(&driver.task);
    driver.count = 1;
    driver_begin_route(&driver.task);
    assert(enemy.flags & ENEMY_DEPARTED);
    enemy.flags = 0;
    driver.count = 2;
    driver_begin_route(&driver.task);
    assert(driver.index == 1 && driver.action == 4 && driver.next_action == 8);
    assert(driver.ticks == 5 && driver.state == DRIVER_WAIT_FOR_PATH);
    assert(driver.distance == 8 && enemy.position.z == 3);
    adjust_driver_speed(&driver.task, 8);
    assert(enemy.speed == 1 && (enemy.flags & VEHICLE_ACCELERATING));
    driver.steer = steer;
    driver_pause(&driver.task);
    assert(driver.next_position.z == 4);

    driver.action = PATROL_CAR_ACTION_COUNT;
    apply_action_patrol_car(&patrol_car);
    driver.action = POLICE_BIKE_ACTION_COUNT;
    apply_action_police_bike(&police_bike);
    driver.action = SEDAN_ACTION_COUNT;
    apply_action_sedan(&sedan);
    assert(!calls);
    enemy.flags |= ENEMY_OBSTACLE;
    apply_action_patrol_car(&patrol_car);
    assert(calls == 1);
    return 0;
}
