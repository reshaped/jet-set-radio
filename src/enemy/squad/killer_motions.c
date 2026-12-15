#include "enemy/enemy_vehicle.h"
#include "enemy/enemy_variant.h"

#pragma opt_common_subs off

void killer_vehicle_motion_ready(Task *task)
{
    signal_vehicle_ready(VEHICLE(task));
}

void killer_vehicle_motion_fire(Task *task)
{
    if (!VEHICLE(task)->started) {
        start_vehicle_overlay(VEHICLE(task), KILLER_VEHICLE_CLIP_FIRE,
                              &enemy_shared_motion_b);
        if (!VEHICLE(task)->sound) {
            VEHICLE(task)->sound =
                play_enemy_sound(task, &VEHICLE(task)->point.position,
                                 PARACHUTIST_VEHICLE_SFX_FIRE);
        }
        return;
    }
    steer_vehicle(VEHICLE(task), KILLER_VEHICLE_CLIP_TURN_LEFT,
                  KILLER_VEHICLE_CLIP_TURN_RIGHT);
}

void killer_vehicle_motion_finish(Task *task)
{
    finish_vehicle_motion(VEHICLE(task), KILLER_VEHICLE_CLIP_FINISH);
}
