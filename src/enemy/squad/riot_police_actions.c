#include "enemy/enemy_vehicle.h"
#include "enemy/enemy_tracking.h"
#include "runtime.h"
#include "enemy/enemy_variant.h"

#include "enemy/squad/member_effect.h"

void riot_police_vehicle_aim(Task *task)
{
    VEHICLE(task)->delay = 1;
    VEHICLE(task)->repeats = VEHICLE(task)->controller->action->repeat_count;
    VEHICLE(task)->action = VEHICLE_ACTION_TRACK_TARGET;
    VEHICLE(task)->index = (rand() / RAND_RANGE) * MEMBER_AIM_COUNT;
    update_vehicle_aim(VEHICLE(task));
}

void riot_police_vehicle_fire(Task *task)
{
    Vehicle *v = VEHICLE(task);
    Vec3 position = v->point.position;

    update_vehicle_aim(v);
    enemy_marker_requested = 1;
    if (--v->delay <= 0 && (v->point.flags & VEHICLE_READY_TO_FIRE)) {
        position.y += MEMBER_EFFECT_HEIGHT;
        create_member_effect(task, &position, v->index);
        v->state = VEHICLE_ANIM_FIRE;
        if (--v->repeats <= 0) {
            v->point.flags &= ~ENEMY_ATTACK_PENDING;
            v->point.flags &= ~ENEMY_ATTACK_REQUEST;
            v->action = VEHICLE_ACTION_CLEAR_AIM;
            v->point.flags &= ~VEHICLE_READY_TO_FIRE;
            v->delay = 0;
        } else {
            v->started = 0;
            v->delay = v->controller->action->repeat_ticks;
            ++v->index;
            if (v->index >= MEMBER_AIM_COUNT) {
                v->index = 0;
            }
        }
    }
}
