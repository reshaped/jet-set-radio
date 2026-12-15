#include "player/player.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "enemy/tank/group.h"
#include "system/member_offset.h"

/* the shot leads the skater by this many ticks of its extrapolated step */
#ifdef JGR_PAL50
#define TARGET_LEAD 17.5F
#else
#define TARGET_LEAD 20.0F
#endif

#pragma opt_common_subs off
#pragma opt_propagation off
void target_tank(Tank *tank)
{
    Vec3 delta;
    unsigned offset;

    njPushMatrixEx();
    njTranslateEx(&tank->point.position);
    rotate_y(tank->point.rotation.y);
    rotate_x(-tank->point.rotation.x);
    rotate_z(-tank->point.rotation.z);
    offset = MEMBER_OFFSET(Tank, barrel_points);
    tank_barrel_targets->dst = (Vec3 *)((char *)tank + offset);
    motion_points(tank->model, tank->pose, 0, &tank_barrel_targets);
    njPopMatrixEx();

    delta = tank->barrel_points[0];
    njSubVector(&delta, &tank->barrel_points[1]);
    aim_toward_vector(&tank->barrel_rotation, &delta, ANGLE_HALF_TURN);

    /* the skater's next step, extrapolated: its last step plus that step's
     * change from the one before */
    delta.x = tank->group->owner->player->position.x * 2 -
              tank->player_position.x * 3 + tank->previous_player_position.x;
    delta.z = tank->group->owner->player->position.z * 2 -
              tank->player_position.z * 3 + tank->previous_player_position.z;
    tank->target.x =
        delta.x * TARGET_LEAD + tank->group->owner->player->position.x;
    tank->target.y = tank->group->owner->player->position.y;
    tank->target.z =
        delta.z * TARGET_LEAD + tank->group->owner->player->position.z;
}
