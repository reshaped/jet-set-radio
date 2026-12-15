#include "enemy/squad/member_assets.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "enemy/vehicle/enemy_vehicle_init.h"

void vehicle_action_start(Task *task)
{
    update_vehicle_aim(VEHICLE(task));
    VEHICLE(task)->action = VEHICLE_ACTION_WAIT;
    VEHICLE(task)->state = VEHICLE_ANIM_IDLE;
    VEHICLE(task)->point.flags = ENEMY_HIDDEN;
    njMemCopy(&VEHICLE(task)->point.rotation, &VEHICLE(task)->initial_rotation,
              sizeof(Angles));
    /* direction is the member's horizontal offset from the group, which
     * update_vehicle_facing reads */
    VEHICLE(task)->direction = VEHICLE(task)->point.position;
    njSubVector(&VEHICLE(task)->direction,
                &VEHICLE(task)->group->enemy->position);
    VEHICLE(task)->direction.y = 0;
    njPushMatrixEx();
    njTranslateEx(&VEHICLE(task)->point.position);
    VEHICLE(task)->body = create_body(4, 1, 0, &enemy_capsule_model);
    njPopMatrixEx();
}

void vehicle_action_wait(Task *task)
{
    if (VEHICLE(task)->point.flags & ENEMY_ATTACK_REQUEST) {
        VEHICLE(task)->action = VEHICLE_ACTION_LOAD_TIMING;
        VEHICLE(task)->state = VEHICLE_ANIM_READY;
    }
}

void vehicle_action_track_yaw(Task *task)
{
    if (VEHICLE(task)->point.flags & ENEMY_ATTACK_REQUEST) {
        VEHICLE(task)->action = VEHICLE_ACTION_LOAD_TIMING;
        VEHICLE(task)->state = VEHICLE_ANIM_READY;
    }
    VEHICLE(task)->point.rotation.y =
        step_angle(VEHICLE(task)->point.rotation.y,
                   VEHICLE(task)->group->enemy->rotation.y,
                   VEHICLE(task)->group->ranges->angle_limit);
}

void vehicle_action_load_timing(Task *task)
{
    VEHICLE(task)->delay = VEHICLE(task)->controller->action->initial_ticks;
    VEHICLE(task)->repeats = VEHICLE(task)->controller->action->repeat_count;
    VEHICLE(task)->action = VEHICLE_ACTION_TRACK_TARGET;
    VEHICLE(task)->index = ENEMY_FIRST_SHOT;
    update_vehicle_aim(VEHICLE(task));
}
