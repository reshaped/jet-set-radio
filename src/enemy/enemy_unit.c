#include "player/player.h"
#include "enemy/waypoint.h"
#include "enemy/squad/enemy_squads.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "ninja_memory.h"
#include "enemy/vehicle/driver.h"
#include "sound/effect_ids.h"
#include "stages/group.h"

#ifdef __MWERKS__
/* DRIVER_POINT and DRIVER_FIELD spell &driver->points[i] and
 * driver->points[i].member as byte offsets. a VehicleWaypoint is 20 bytes, so
 * the offset is (i * 4 + i) * 4 */
#define DRIVER_POINT(driver, i)                                                \
    ((VehicleWaypoint *)((char *)(driver)->points +                            \
                         (((i) << 2) + (unsigned)(i)) * 4))
#define DRIVER_FIELD(type, driver, i, member)                                  \
    (*(type *)((char *)&(driver)->points[0].member +                           \
               (((i) << 2) + (unsigned)(i)) * 4))
#else
#define DRIVER_POINT(driver, i) (&(driver)->points[i])
#define DRIVER_FIELD(type, driver, i, member) ((driver)->points[i].member)
#endif
#define DRIVER(t) ((VehicleDriver *)(t))

void init_vehicle_driver(Task *task)
{
    VehicleDriver *driver = (VehicleDriver *)task;

    driver->index = 0;
    driver->reserved = 0;
    driver->brake_distance = 0.0F;
    driver->brake_ticks = 0;
    driver->state = DRIVER_BEGIN_ROUTE;
    driver->steer = 0;
}

void destroy_vehicle_driver(Task *task)
{
    free_effect_id(task->id);
}

void update_vehicle_driver(Task *task)
{
    VehicleDriver *driver = (VehicleDriver *)task;

#ifdef NONMATCHING
    if (!driver->enemy || !driver->enemy->player ||
        (unsigned)driver->state >= DRIVER_STATE_COUNT) {
        return;
    }
#endif
    if (driver->enemy->flags & ENEMY_DEPARTED) {
        return;
    }
    if (driver->enemy->flags & VEHICLE_PAUSE_ROUTE) {
        driver->state = DRIVER_PAUSED;
    }
    driver->before(task);
    driver_states[driver->state](task);
    driver->enemy->target_position = driver->enemy->player->position;
    driver->after(task);
    if (driver->enemy->flags & VEHICLE_ACTION_COMPLETE) {
        ((EnemyGroup *)driver->enemy->task.parent)->flags |= ENEMY_GROUP_SIGNAL;
    }
}

void driver_begin_route(Task *task)
{
    VehicleDriver *driver = (VehicleDriver *)task;
    Vec3 next, delta;

#ifdef NONMATCHING
    if (!driver->points || driver->count < 2) {
        driver->enemy->flags |= ENEMY_DEPARTED;
        return;
    }
#endif
    driver->index = 0;
    driver->action = DRIVER_FIELD(int, driver, driver->index, action);
    driver->enemy->vertical_speed = 0.0F;
    driver->enemy->speed = 0.0F;
    driver->enemy->flags |= VEHICLE_WAYPOINT_REACHED | VEHICLE_CULLED;
    driver->index = 1;
    driver->next_action = DRIVER_FIELD(int, driver, driver->index, action);
    driver->enemy->position = driver->next_position =
        driver->points[0].position;
    next = driver->points[1].position;
    delta.x = next.x - driver->next_position.x;
    delta.y = next.y - driver->next_position.y;
    delta.z = next.z - driver->next_position.z;
    aim_toward_vector(&driver->enemy->rotation, &delta, ANGLE_HALF_TURN);
    set_driver_braking(task);
    set_driver_ticks(task);
    driver->state = DRIVER_WAIT_FOR_PATH;
}

void driver_wait_for_path(Task *task)
{
    VehicleDriver *driver = (VehicleDriver *)task;
    if (poll_enemy_trigger(driver->enemy)) {
        driver->enemy->speed = driver->points->speed;
        driver->enemy->flags &= ~ENEMY_HIDDEN;
        driver->enemy->flags &= ~ENEMY_WAIT_PATH;
        driver->state = DRIVER_FOLLOW_ROUTE;
    }
}

void driver_follow_route(Task *task)
{
    DRIVER(task)->distance = advance_driver(task);
}

void driver_pause(Task *task)
{
    if (DRIVER(task)->steer) {
        DRIVER(task)->steer(DRIVER(task));
    }
}

void adjust_driver_speed(Task *task, float distance)
{
    VehicleDriver *driver = (VehicleDriver *)task;
    float speed = DRIVER_FIELD(float, driver, driver->index, speed);

    if (distance <= driver->brake_distance && driver->enemy->speed > speed) {
#ifdef NONMATCHING
        if (driver->brake_ticks > 0) {
            --driver->brake_ticks;
        }
#else
        --driver->brake_ticks;
#endif
        driver->enemy->speed -= driver->drive->deceleration;
        if (driver->enemy->speed < speed) {
            driver->enemy->speed = speed;
        }
    }
    if (driver->enemy->speed < speed) {
        driver->enemy->speed += driver->drive->acceleration;
        if (driver->enemy->speed > speed) {
            driver->enemy->speed = speed;
        }
        driver->enemy->flags |= VEHICLE_ACCELERATING;
    } else {
        driver->enemy->flags &= ~VEHICLE_ACCELERATING;
    }
}

int turn_driver(Task *task, Angles *angles, Vec3 *delta, float distance)
{
    Angles goal;
    int difference, step;

    njMemCopy(angles, &DRIVER(task)->enemy->rotation, sizeof(Angles));
    if (distance < DRIVER(task)->drive->waypoint_radius) {
        return 1;
    }
    if (!(DRIVER(task)->enemy->flags & ENEMY_AIRBORNE)) {
        aim_toward_vector(&goal, delta, ANGLE_HALF_TURN);
        difference = signed_angle_difference(angles->y, goal.y);
        difference = difference < 0 ? -difference : difference;
        if (DRIVER(task)->turn > difference) {
            DRIVER(task)->turn = difference;
        } else if (DRIVER(task)->turn < DRIVER(task)->drive->max_turn) {
            step = DRIVER(task)->drive->turn_step;
            if (DRIVER(task)->enemy->flags & VEHICLE_TURNING) {
                step *= 2;
            }
            DRIVER(task)->turn =
                step_angle(DRIVER(task)->turn, difference, step);
            if (DRIVER(task)->turn > DRIVER(task)->drive->max_turn) {
                DRIVER(task)->turn = DRIVER(task)->drive->max_turn;
            }
        }
        angles->x = step_angle(angles->x, goal.x, DRIVER(task)->turn);
        angles->y = step_angle(angles->y, goal.y, DRIVER(task)->turn);
    }
    return 0;
}

float advance_driver(Task *task)
{
    VehicleDriver *driver = (VehicleDriver *)task;
    VehicleWaypoint *point = DRIVER_POINT(driver, driver->index);
    Angles angles;
    Vec3 delta;
    float distance, speed;

    if (driver->enemy->flags & ENEMY_OBSTACLE) {
        return 0.0F;
    }
    delta.x = point->position.x - driver->enemy->position.x;
    delta.y = 0.0F;
    delta.z = point->position.z - driver->enemy->position.z;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    if (!(driver->enemy->flags & ENEMY_AIRBORNE)) {
        adjust_driver_speed(task, distance);
    }
    if (turn_driver(task, &angles, &delta, distance)) {
        driver->action = DRIVER_FIELD(int, driver, driver->index, action);
        driver->enemy->flags |= VEHICLE_WAYPOINT_REACHED;
        ++driver->index;
        if (driver->index >= driver->count) {
            driver->index = 0;
        }
        set_driver_braking(task);
        set_driver_ticks(task);
        driver->next_action = DRIVER_FIELD(int, driver, driver->index, action);
        point = DRIVER_POINT(driver, driver->index);
        delta.x = point->position.x - driver->enemy->position.x;
        delta.y = 0.0F;
        delta.z = point->position.z - driver->enemy->position.z;
        distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    }
    angles_to_vector(&angles, &delta);
    if (driver->enemy->flags & ENEMY_AIRBORNE) {
        speed = driver->enemy->speed;
    } else {
        speed = driver->enemy->speed * driver->drive->speed_scale;
    }
    driver->next_position.x = driver->enemy->position.x + delta.x * speed;
    driver->next_position.y =
        driver->enemy->position.y + driver->enemy->vertical_speed;
    driver->next_position.z = driver->enemy->position.z + delta.z * speed;
    --driver->ticks;
    return distance;
}

void set_driver_braking(Task *task)
{
    float target =
        DRIVER_FIELD(float, DRIVER(task), DRIVER(task)->index, speed);
#ifdef NONMATCHING
    unsigned ticks = braking_ticks(DRIVER(task)->enemy->speed, target,
                                   DRIVER(task)->drive->deceleration);
#else
    unsigned ticks = ceil((DRIVER(task)->enemy->speed - target) /
                          DRIVER(task)->drive->deceleration);
#endif
    DRIVER(task)->brake_distance =
        (DRIVER(task)->enemy->speed -
         DRIVER(task)->drive->deceleration * 0.5F * (ticks + 1)) *
        (ticks + 1);
    DRIVER(task)->brake_ticks = ticks + 1;
}

void set_driver_ticks(Task *task)
{
    Vec3 delta;
    VehicleWaypoint *point = DRIVER_POINT(DRIVER(task), DRIVER(task)->index);
    float speed = DRIVER(task)->enemy->speed;
    float total, distance;

    delta.x = point->position.x - DRIVER(task)->enemy->position.x;
    delta.y = point->position.y - DRIVER(task)->enemy->position.y;
    delta.z = point->position.z - DRIVER(task)->enemy->position.z;
    distance =
        game_sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    DRIVER(task)->distance = distance;
    if (speed > point->speed) {
        if (distance < DRIVER(task)->brake_distance) {
            DRIVER(task)->ticks = DRIVER(task)->brake_ticks;
        } else {
            distance -= DRIVER(task)->brake_distance;
            DRIVER(task)->ticks = DRIVER(task)->brake_ticks;
            /* the port skips the divide at a speed of 0 or less. the
             * original divides even then */
#ifdef NONMATCHING
            if (speed > 0.0F) {
                DRIVER(task)->ticks += (int)(distance / speed);
            }
#else
            DRIVER(task)->ticks += distance / speed;
#endif
        }
    } else if (speed < point->speed) {
        DRIVER(task)->ticks = 0;
        total = 0.0F;
        while (total < distance) {
#ifdef NONMATCHING
            float next_total;
#endif
            if (speed < point->speed) {
                speed += DRIVER(task)->drive->acceleration;
                if (speed > point->speed) {
                    speed = point->speed;
                }
            }
            /* when total stops growing, the port stops, and the original loops
             * forever */
#ifdef NONMATCHING
            next_total = total + speed;
            if (next_total <= total) {
                break;
            }
            total = next_total;
#else
            total += speed;
#endif
            ++DRIVER(task)->ticks;
        }
    } else {
        /* with the speeds equal, the original divides by the enemy's speed
         * even when it is 0. the port sets ticks to 0 for a speed of 0 or
         * less */
#ifdef NONMATCHING
        DRIVER(task)->ticks = DRIVER(task)->enemy->speed > 0.0F
                                  ? (int)(distance / DRIVER(task)->enemy->speed)
                                  : 0;
#else
        DRIVER(task)->ticks = distance / DRIVER(task)->enemy->speed;
#endif
    }
}
