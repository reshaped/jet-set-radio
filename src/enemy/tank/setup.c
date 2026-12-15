/* setup_tank_group is enemy_setup's entry for ENEMY_TANK, and
 * setup_tank_vehicles its entry for ENEMY_TANK_CONVOY */
#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/tank/group.h"
#include "enemy/vehicle/enemy_vehicle_init.h"

#pragma opt_propagation off
void setup_tank_group(Task *task, EnemySpawn *spawn)
{
    EnemyTask *owner = (EnemyTask *)task;
    TankGroup *group;
    SquadActionTask *controller;
    unsigned i;
    ChainPoint *tail = 0;
    unsigned offset;

    group = (TankGroup *)create_task(
        task, update_tank_group, 0, init_tank_group, destroy_tank_group,
        sizeof(TankGroup), allocate_effect_id(), 0);
    controller = (SquadActionTask *)create_task(
        task, update_squad_action, 0, init_squad_action, destroy_squad_action,
        sizeof(SquadActionTask), allocate_effect_id(), 0);
    group->owner = owner;
    group->movement = &tank_movement;
    group->count = spawn->count;
    group->data = spawn->data;
    controller->owner = owner;
    controller->action = &tank_timing;
    /* owner->count, the number of tanks, must be 1 to 5: tank_formations
     * holds a formation for each */
    owner->formation = tank_formations[owner->count - 1];
    owner->chain = 0;

    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&owner->position);
    rotate_y(owner->rotation.y + ANGLE_HALF_TURN);
    i = 0;
    /* offset is member i's byte offset into owner->formation */
    offset = i << 1;
    offset = (offset + i) << 2;
    while (i < (unsigned)owner->count) {
        Tank *member = (Tank *)create_task(
            task, (TaskCallback)update_tank, (TaskCallback)draw_tank,
            (TaskCallback)init_tank, (TaskCallback)destroy_tank, sizeof(Tank),
            allocate_effect_id(), 0);
        member->group = group;
        member->point.next = 0;
        if (!i) {
            owner->chain = &member->point;
        }
        if (tail) {
            tail->next = &member->point;
        }
        tail = &member->point;
        tail->index = i;
        transform_point((Vec3 *)((char *)owner->formation + offset),
                        &tail->position);
        tail->goal.x = member->center.x = tail->position.x;
        tail->goal.y = member->center.y = tail->position.y;
        tail->goal.z = member->center.z = tail->position.z;
        offset += sizeof(Vec3);
        ++i;
    }
    njPopMatrixEx();
}
#pragma opt_propagation reset

void setup_tank_vehicles(Task *task, EnemySpawn *spawn)
{
    EnemyTask *owner = (EnemyTask *)task;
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
    group->enemy = owner;
    group->ranges = &tank_ranges;
    controller->owner = owner;
    controller->action = &tank_timing;
    owner->chain = 0;

    ++entry;
    for (i = 0; i < spawn->count - 1; ++i, ++entry) {
        Tank *member = (Tank *)create_task(
            task, (TaskCallback)update_tank_stationary,
            (TaskCallback)draw_tank_stationary, (TaskCallback)init_tank,
            (TaskCallback)destroy_tank, sizeof(Tank), allocate_effect_id(), 0);
        member->group = (TankGroup *)group;
        member->point.next = 0;
        if (!owner->chain) {
            owner->chain = &member->point;
        } else if (tail) {
            tail->next = &member->point;
        }
        tail = &member->point;
        tail->index = i;
        tail->goal = tail->position = entry->position;
        njMemCopy(&member->point.rotation, &entry->rotation, sizeof(Angles));
        member->point.rotation.y += ANGLE_HALF_TURN;
    }
}
