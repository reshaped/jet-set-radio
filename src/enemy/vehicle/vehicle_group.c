#include "player/player.h"
#include "motion/angles.h"
#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_vehicle.h"
#include "motion/aim.h"
#include "enemy/vehicle/enemy_vehicle_init.h"
#include "sound/playback.h"
#include "object/route_guide.h"
#include "stages/group.h"

#define GROUP(t) ((VehicleGroup *)(t))

void init_vehicle_group(Task *task)
{
    GROUP(task)->state = VEHICLE_GROUP_START;
    GROUP(task)->sound = 0;
}

void destroy_vehicle_group(Task *task)
{
    free_effect_id(task->id);
}

void update_vehicle_group(Task *task)
{
    VehicleGroup *group = GROUP(task);
    /* @bug nothing clears the group's ENEMY_STOP_REQUEST. once it is set,
     * every tick runs vehicle_group_stop, and vehicle_group_wait_for_parts
     * never runs */
    if (group->enemy->flags & ENEMY_STOP_REQUEST) {
        group->state = VEHICLE_GROUP_STOP;
    } else if (group->enemy->flags & ENEMY_ATTACK_REQUEST) {
        group->state = VEHICLE_GROUP_AIM;
    }
    if (group->sound) {
        if (group->sound->finished) {
            delete_task(&group->sound->task);
            group->sound = 0;
        } else {
            position_effect(group->sound, &group->enemy->position);
        }
    }
    vehicle_group_states[group->state](task);
}

void vehicle_group_start(Task *task)
{
    GROUP(task)->enemy->position = GROUP(task)->enemy->start;
    njMemCopy(&GROUP(task)->enemy->rotation,
              &GROUP(task)->enemy->initial_rotation, sizeof(Angles));
    GROUP(task)->enemy->leader = 0;
    GROUP(task)->enemy->follower = 0;
    GROUP(task)->enemy->timer = 0;
    GROUP(task)->reserved[1] = 0;
    GROUP(task)->state = VEHICLE_GROUP_WAIT_FOR_MEMBERS;
    GROUP(task)->enemy->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    angles_to_vector(&GROUP(task)->enemy->rotation, &GROUP(task)->direction);
}

void vehicle_group_wait_for_members(Task *task)
{
    VehicleGroup *group = GROUP(task);
    int ready;
    ChainPoint *point;
    if (group->enemy->flags & ENEMY_HIDDEN) {
        point = group->enemy->chain;
        ready = 0;
        if (point) {
            while (point) {
                if (!(point->flags & ENEMY_HIDDEN)) {
                    ready = 1;
                    break;
                }
                point = point->next;
            }
        } else {
            ready = 1;
        }
        if (ready) {
            group->enemy->flags &= ~(ENEMY_WAIT_PATH | ENEMY_HIDDEN);
            group->state = VEHICLE_GROUP_WAIT_FOR_TARGET;
        } else {
            return;
        }
    }
}

void vehicle_group_wait_for_target(Task *task)
{
    VehicleGroup *group = GROUP(task);
    if (poll_enemy_trigger(group->enemy) && !route_guide_active &&
        player_region >= 0) {
        group->enemy->flags |= ENEMY_ATTACK_REQUEST;
        group->state = VEHICLE_GROUP_AIM;
    }
}

void vehicle_group_aim(Task *task)
{
    aim_vehicle_group(GROUP(task));
    if (route_guide_active ||
        !(GROUP(task)->enemy->flags & ENEMY_ATTACK_REQUEST) ||
        !poll_enemy_trigger(GROUP(task)->enemy)) {
        GROUP(task)->state = VEHICLE_GROUP_RESET;
        GROUP(task)->enemy->flags &= ~ENEMY_ATTACK_REQUEST;
    } else {
        GROUP(task)->enemy->flags |= VEHICLE_GROUP_AIMING;
    }
}

void vehicle_group_reset(Task *task)
{
    VehicleGroup *group = GROUP(task);
    group->enemy->timer = 0;
    group->enemy->flags &= ~VEHICLE_GROUP_AIMING;
    group->state = VEHICLE_GROUP_WAIT_FOR_TARGET;
}

void vehicle_group_stop(Task *task)
{
    VehicleGroup *group = GROUP(task);
    ChainPoint *point = group->enemy->chain;
    if (group->enemy->flags & ENEMY_HIDDEN) {
        group->enemy->flags |= ENEMY_DEPARTED;
    }
    while (point) {
        point->flags |= ENEMY_STOP_REQUEST;
        point = point->next;
    }
    group->state = VEHICLE_GROUP_WAIT_FOR_PARTS;
}

void vehicle_group_wait_for_parts(Task *task)
{
    VehicleGroup *group = GROUP(task);
    ChainPoint *point = group->enemy->chain;
    if (!(group->enemy->flags & ENEMY_DEPARTED) &&
        group->remaining_parts <= 0) {
        while (point) {
            if (!(point->flags & ENEMY_DEPARTED)) {
                return;
            }
            point = point->next;
        }
        group->enemy->flags |= ENEMY_DEPARTED;
    }
}

void aim_vehicle_group(VehicleGroup *group)
{
    Vec3 delta;
    delta.x = group->enemy->player->position.x - group->enemy->position.x;
    delta.y = 0;
    delta.z = group->enemy->player->position.z - group->enemy->position.z;
    aim_toward_vector(&group->enemy->rotation, &delta, ANGLE_HALF_TURN);
    group->direction = delta;
}

void setup_patrol_car_squad(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    VehicleGroup *group;
    unsigned i;
    ChainPoint *tail = 0;
    VehicleSpawn *entry = spawn->data;
    SquadActionTask *controller;

    group = (VehicleGroup *)create_task(
        task, update_vehicle_group, 0, init_vehicle_group,
        destroy_vehicle_group, sizeof(VehicleGroup), allocate_effect_id(), 0);
    controller = (SquadActionTask *)create_task(
        task, update_squad_action, 0, init_squad_action, destroy_squad_action,
        sizeof(SquadActionTask), allocate_effect_id(), 0);
    group->enemy = enemy;
    group->ranges = &vehicle_ranges;
    group->remaining_parts = 0;
    controller->owner = enemy;
    controller->action = &vehicle_timing;

    enemy->chain = 0;
    ++entry;
    for (i = 0; i < spawn->count - 1; ++i, ++entry) {
        int id = allocate_effect_id();
        if (entry->part == VEHICLE_SPAWN_MEMBER) {
            Vehicle *v = (Vehicle *)create_task(
                task, update_vehicle, draw_vehicle, init_vehicle,
                destroy_vehicle, sizeof(Vehicle), id, 0);
            v->group = group;
            v->controller = controller;
            v->point.next = 0;
            if (!enemy->chain) {
                enemy->chain = &v->point;
            } else if (tail) {
                tail->next = &v->point;
            }
            tail = &v->point;
            tail->index = i;
            tail->goal = tail->position = entry->position;
            njMemCopy(&v->initial_rotation, &entry->rotation, sizeof(Angles));
            v->initial_rotation.y += ANGLE_HALF_TURN;
        } else {
            VehiclePart *part = (VehiclePart *)create_task_with_arg(
                task, update_vehicle_part, draw_vehicle_part, init_vehicle_part,
                destroy_vehicle_part, sizeof(VehiclePart), id,
                (void *)entry->part, 0);
            part->position = entry->position;
            part->group = group;
            njMemCopy(&part->rotation, &entry->rotation, sizeof(Angles));
            part->rotation.y += ANGLE_HALF_TURN;
            ++group->remaining_parts;
        }
    }
    if (!enemy->chain) {
        delete_task(&controller->task);
    }
}

int select_vehicle_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        return rand() / RAND_RANGE < 0.5F ? VEHICLE_SFX_WAKE_A
                                          : VEHICLE_SFX_WAKE_B;
    case ENEMY_CUE_AIM:
        return VEHICLE_SFX_AIM;
    case ENEMY_CUE_ATTACK:
        return VEHICLE_SFX_FIRE;
    case ENEMY_CUE_ONISHIMA:
        return 12;
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_DISPATCH:
    case ENEMY_CUE_MOVE:
        break;
    }
    return -1;
}
