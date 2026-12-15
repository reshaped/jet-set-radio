#include "enemy/enemy_vehicle.h"
#include "enemy/enemy_variant.h"

#pragma opt_common_subs off

void parachutist_vehicle_motion_idle(Task *task)
{
    if (!VEHICLE(task)->started) {
        start_vehicle_motion(VEHICLE(task), PARACHUTIST_VEHICLE_CLIP_IDLE);
    } else {
        advance_motion(VEHICLE(task)->motion, &VEHICLE(task)->frame, 1,
                       MOTION_LOOP);
    }
}

void parachutist_vehicle_motion_ready(Task *task)
{
    if (!VEHICLE(task)->started) {
        VEHICLE(task)->motion =
            VEHICLE(task)->motions[PARACHUTIST_VEHICLE_CLIP_IDLE];
        VEHICLE(task)->frame = 0;
        VEHICLE(task)->point.flags |= VEHICLE_READY_TO_FIRE;
        ++VEHICLE(task)->started;
    } else {
        advance_motion(VEHICLE(task)->motion, &VEHICLE(task)->frame, 1,
                       MOTION_LOOP);
    }
}

void parachutist_vehicle_motion_fire(Task *task)
{
    if (!VEHICLE(task)->started) {
        start_vehicle_overlay(VEHICLE(task), PARACHUTIST_VEHICLE_CLIP_FIRE,
                              &enemy_shared_motion_b);
    } else {
        advance_vehicle_fire(VEHICLE(task));
    }
}

void parachutist_vehicle_motion_finish(Task *task)
{
    finish_vehicle_motion(VEHICLE(task), PARACHUTIST_VEHICLE_CLIP_IDLE);
}

void riot_police_vehicle_motion_ready(Task *task)
{
    signal_vehicle_ready(VEHICLE(task));
}

void riot_police_vehicle_motion_fire(Task *task)
{
    if (!VEHICLE(task)->started) {
        start_vehicle_overlay(VEHICLE(task), RIOT_POLICE_VEHICLE_CLIP_FIRE,
                              &enemy_shared_motion_c);
        if (!VEHICLE(task)->sound) {
            VEHICLE(task)->sound =
                play_enemy_sound(task, &VEHICLE(task)->point.position,
                                 RIOT_POLICE_VEHICLE_SFX_FIRE);
        }
        return;
    }
    steer_vehicle(VEHICLE(task), RIOT_POLICE_VEHICLE_CLIP_TURN_LEFT,
                  RIOT_POLICE_VEHICLE_CLIP_TURN_RIGHT);
}

void riot_police_vehicle_motion_finish(Task *task)
{
    finish_vehicle_motion(VEHICLE(task), RIOT_POLICE_VEHICLE_CLIP_FINISH);
}
