#include "motion/aim.h"
#include "enemy/tank/group.h"

void move_tank_forward(TankGroup *group)
{
    Vec3 direction;
    angles_to_vector(&group->owner->rotation, &direction);
    group->position.x += direction.x * group->owner->speed;
    group->position.y += direction.y * group->owner->speed;
    group->position.z += direction.z * group->owner->speed;
}
