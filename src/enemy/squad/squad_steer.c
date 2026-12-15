#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

static void adjust_squad_route_speed(Task *task, float distance)
{
    float target = SQUAD_WAYPOINT_SPEED(GROUP(task));

    if (distance <= GROUP(task)->braking_distance &&
        GROUP(task)->owner->speed > target) {
        --GROUP(task)->braking_ticks;
        GROUP(task)->owner->speed -= GROUP(task)->movement->deceleration;
        if (GROUP(task)->owner->speed < target) {
            GROUP(task)->owner->speed = target;
        }
    }
    if (GROUP(task)->owner->speed < target) {
        GROUP(task)->owner->speed += GROUP(task)->movement->acceleration;
        if (GROUP(task)->owner->speed > target) {
            GROUP(task)->owner->speed = target;
        }
    }
}

int aim_squad_route(Task *task, Vec3 *delta, float distance)
{
    if (distance < GROUP(task)->movement->arrival_distance) {
        return 1;
    }
    aim_toward_vector(&GROUP(task)->owner->rotation, delta,
                      GROUP(task)->movement->turn_step);
    return 0;
}

int face_squad_route(Task *task)
{
    Vec3 delta;
    Angles rotation;
    njMemCopy(&rotation, &GROUP(task)->owner->rotation, sizeof(rotation));
    delta = *GROUP(task)->owner->target;
    njSubVector(&delta, &GROUP(task)->owner->position);
    aim_toward_vector(&rotation, &delta, ANGLE_HALF_TURN);
    GROUP(task)->owner->rotation.y =
        step_angle(GROUP(task)->owner->rotation.y, rotation.y,
                   GROUP(task)->movement->turn_step);
    return GROUP(task)->owner->rotation.y == rotation.y;
}

int advance_squad_route(Task *task)
{
    Vec3 delta = *GROUP(task)->owner->target;
    float distance;
    int arrived = 0;

    njSubVector(&delta, &GROUP(task)->owner->position);
    distance =
        game_sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    adjust_squad_route_speed(task, distance);
    if (aim_squad_route(task, &delta, distance)) {
        arrived = 1;
    }
    angles_to_vector(&GROUP(task)->owner->rotation, &delta);
    GROUP(task)->owner->position.x += delta.x * GROUP(task)->owner->speed;
    GROUP(task)->owner->position.y += delta.y * GROUP(task)->owner->speed;
    GROUP(task)->owner->position.z += delta.z * GROUP(task)->owner->speed;
    return arrived;
}
