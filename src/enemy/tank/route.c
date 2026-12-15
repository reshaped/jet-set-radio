#include "motion/aim.h"
#include "motion/math.h"
#include "enemy/tank/group.h"

static void adjust_tank_route_speed(TankGroup *group, float distance)
{
    float target = SQUAD_WAYPOINT_SPEED(group);

    if (distance <= group->braking_distance && group->owner->speed > target) {
        --group->braking_ticks;
        group->owner->speed -= group->movement->deceleration;
        if (group->owner->speed < target) {
            group->owner->speed = target;
        }
    }
    if (group->owner->speed < target) {
        group->owner->speed += group->movement->acceleration;
        if (group->owner->speed > target) {
            group->owner->speed = target;
        }
    }
}

static int aim_tank_route(TankGroup *group, Vec3 *delta, float distance)
{
    if (distance < group->movement->arrival_radius) {
        return 1;
    }
    aim_toward_vector(&group->owner->rotation, delta,
                      group->movement->max_steering_step);
    return 0;
}

int advance_tank_route(TankGroup *group)
{
    int arrived = 0;
    Vec3 delta;
    float distance, speed;
    Vec3 *target = group->owner->target;

    delta.x = target->x - group->owner->position.x;
    delta.y = 0.0F;
    delta.z = target->z - group->owner->position.z;
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    if (!(group->owner->flags & ENEMY_AIRBORNE)) {
        adjust_tank_route_speed(group, distance);
    }
    if (aim_tank_route(group, &delta, distance)) {
        arrived = 1;
    }
    angles_to_vector(&group->owner->rotation, &delta);
    if (group->owner->flags & ENEMY_AIRBORNE) {
        speed = group->owner->speed;
    } else {
        speed = group->owner->speed * group->movement->ground_speed_scale;
    }
    group->position.y = group->owner->position.y + group->owner->vertical_speed;
    group->position.x = delta.x * speed + group->owner->position.x;
    group->position.z = delta.z * speed + group->owner->position.z;
    return arrived;
}

void calculate_tank_braking(TankGroup *group)
{
#ifdef NONMATCHING
    unsigned ticks =
        braking_ticks(group->owner->speed, SQUAD_WAYPOINT_SPEED(group),
                      group->movement->deceleration);
#else
    unsigned ticks = ceil((group->owner->speed - SQUAD_WAYPOINT_SPEED(group)) /
                          group->movement->deceleration);
#endif
    group->braking_distance =
        (group->owner->speed -
         group->movement->deceleration * 0.5F * (ticks + 1)) *
        (ticks + 1);
    group->braking_ticks = ticks + 1;
}
