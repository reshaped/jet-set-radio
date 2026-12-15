#include "motion/aim.h"
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

void move_squad_forward(Task *task)
{
    Vec3 direction;
    angles_to_vector(&GROUP(task)->owner->rotation, &direction);
    GROUP(task)->owner->position.x += direction.x * GROUP(task)->owner->speed;
    GROUP(task)->owner->position.y += direction.y * GROUP(task)->owner->speed;
    GROUP(task)->owner->position.z += direction.z * GROUP(task)->owner->speed;
}

int move_squad_to_height(Task *task, float height)
{
    float delta = GROUP(task)->owner->position.y - height;
    GROUP(task)->owner->speed = GROUP(task)->movement->approach_speed;
    if (delta > GROUP(task)->movement->snap_distance) {
        if (delta > GROUP(task)->owner->speed) {
            GROUP(task)->owner->position.y -= GROUP(task)->owner->speed;
        } else {
            GROUP(task)->owner->position.y -= delta;
        }
        return 0;
    }
    if (delta < -GROUP(task)->movement->snap_distance) {
        if (-delta > GROUP(task)->owner->speed) {
            GROUP(task)->owner->position.y += GROUP(task)->owner->speed;
        } else {
            GROUP(task)->owner->position.y -= delta;
        }
        return 0;
    }
    return 1;
}

void read_squad_ground(Task *task)
{
    if (GROUP(task)->owner->speed != 0.0F) {
        if (GROUP(task)->hits) {
            GROUP(task)->ground = *(Vec3 *)GROUP(task)->hits->data;
            GROUP(task)->owner->flags &= ~ENEMY_AIRBORNE;
        } else {
            GROUP(task)->owner->flags |= ENEMY_AIRBORNE;
        }
    }
}
