#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/helicopter/helicopter.h"
#include "system/member_offset.h"
#include "task/pool.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif
/* the HELICOPTER_START action. start v at points[0] at its speed, facing
 * points[1]. v stays hidden until helicopter_wait_for_path shows it.
 * points[0]'s waypoint flags only set helicopter flags, whatever
 * WAYPOINT_REVERSE says */
void helicopter_start(Helicopter *v)
{
    Vec3 delta;
    unsigned points_offset;
    unsigned flags;
    Helicopter *dest;

    /* dest is always v. the read through points_offset is points[0].speed.
     * these spellings build the original's code */
    (dest = v)->phase = 0;
    dest->ticks = 0;
    (dest = v)->cooldown = 0;
    dest->loop = v->motions[HELICOPTER_CLIP_LOOP];
    (dest = v)->detail = 0;
    dest->loop_frame = 0;
    dest->part_frame[0] = 0;
    points_offset = MEMBER_OFFSET(Helicopter, points);
    dest->hits = 0;

    v->enemy->speed = (*(EnemyWaypoint **)((char *)v + points_offset))->speed;
    /* the next line stores position again, as the original does */
    v->enemy->position = v->points[0].position;
    v->enemy->position = v->next_position = v->points[0].position;
    v->index = 1;
    v->direction = 1;
    v->enemy->flags = ENEMY_HIDDEN | ENEMY_WAIT_PATH;
    v->enemy->target = &v->points[1].position;

    delta = v->points[1].position;
    njSubVector(&delta, &v->enemy->position);
    aim_toward_vector(&v->enemy->rotation, &delta, ANGLE_HALF_TURN);
    v->previous_yaw = v->enemy->rotation.y;
    v->tilt = 0;
    v->action = HELICOPTER_WAIT_FOR_PATH;
    v->step = HELICOPTER_ANIM_MOVE;
    clear_bytes(v->part_fade, sizeof(v->part_fade));
    clear_bytes(v->part_frame, sizeof(v->part_frame));

    flags = v->points[0].flags;
    if (flags & WAYPOINT_LOCK_DIRECTION) {
        v->enemy->flags |= HELICOPTER_LOCK_DIRECTION;
    }
    if (flags & WAYPOINT_DETAIL) {
        v->enemy->flags |= HELICOPTER_ALLOW_DETAIL;
    }
    if (flags & WAYPOINT_AIM) {
        v->enemy->flags |= HELICOPTER_ALLOW_AIM;
    }
}
