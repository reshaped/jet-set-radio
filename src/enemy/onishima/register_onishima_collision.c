#include "collision/body_model.h"
#include "enemy/ground_probe.h"
#include "collision/motion_call.h"
#include "enemy/onishima/onishima.h"
#include "collision/contact.h"
#include "task/draw.h"

/* the probe runs from PROBE_RISE above owner->position to PROBE_DROP below
 * next_position. at an obstacle it starts WALL_OFFSET out along normal */
#define PROBE_RISE 3
#define PROBE_DROP 1
#define WALL_OFFSET 5

/* the capsule takes Onishima's pose within BODY_RANGE of the skater. out
 * to REFRESH_RANGE the bodies only move with him */
#define BODY_RANGE 50
#define REFRESH_RANGE 70

void register_onishima_collision(Task *task)
{
    Vec3 start, end;
    EnemyTask *owner = ONISHIMA(task)->owner;

    if ((owner->flags & ENEMY_AIRBORNE) || owner->speed != 0 ||
        owner->vertical_speed != 0) {
        start = owner->position;
        end = ONISHIMA(task)->next_position;
        start.y += PROBE_RISE;
        end.y -= PROBE_DROP;
        if (ONISHIMA(task)->owner->flags & ENEMY_OBSTACLE) {
            start.x += ONISHIMA(task)->normal.x * WALL_OFFSET;
            start.z += ONISHIMA(task)->normal.z * WALL_OFFSET;
        }
        PROBE_GROUND(ONISHIMA(task), start, end, 99);
    } else {
        ONISHIMA(task)->hits = 0;
    }
    if (ONISHIMA(task)->owner->distance < BODY_RANGE) {
        /* the read through offset is ONISHIMA(task)->motion */
        unsigned offset = MEMBER_OFFSET(Onishima, motion);
        REGISTER_MOTION(body_call, ONISHIMA(task)->capsule,
                        *(Motion **)((char *)ONISHIMA(task) + offset), 0,
                        &ONISHIMA(task)->body_hits, task->id);
        if (ONISHIMA(task)->owner->flags & ENEMY_ATTACK_REQUEST) {
            motion_points(ONISHIMA(task)->model, ONISHIMA(task)->motion, 0,
                          &onishima_joint_target);
            njPushMatrixEx();
            njUnitMatrix(0);
            njTranslateEx(onishima_joint_target->dst);
            REGISTER_MOTION(body_call, ONISHIMA(task)->sphere, 0, 0, 0,
                            task->id);
            njPopMatrixEx();
        } else {
            refresh_body_position(ONISHIMA(task)->sphere);
        }
    } else if (ONISHIMA(task)->owner->distance < REFRESH_RANGE) {
        refresh_body_position(ONISHIMA(task)->capsule);
        refresh_body_position(ONISHIMA(task)->sphere);
        ONISHIMA(task)->body_hits = 0;
    } else {
        ONISHIMA(task)->body_hits = 0;
    }
}
