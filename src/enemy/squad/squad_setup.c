#include "enemy/enemy_banks.h"
#include "enemy/squad/squad_member.h"
#include "sound/effect_ids.h"

void setup_rocket_squad(Task *task, EnemySpawn *spawn)
{
    SquadGroup *group;
    SquadActionTask *controller;
    unsigned i;
    ChainPoint *previous = 0;

    group = (SquadGroup *)create_task(
        task, update_squad_group, 0, init_squad_group, destroy_squad_group,
        sizeof(SquadGroup), allocate_effect_id(), 0);
    controller = (SquadActionTask *)create_task(
        task, update_squad_action, 0, init_squad_action, destroy_squad_action,
        sizeof(SquadActionTask), allocate_effect_id(), 0);
    group->owner = (EnemyTask *)task;
    group->count = spawn->count;
    group->data = spawn->data;
    controller->owner = (EnemyTask *)task;
    if (spawn->type == ENEMY_ROCKET_ALT) {
        group->movement = &squad_alt_movement;
        controller->action = &squad_alt_action;
    } else {
        group->movement = &squad_movement;
        controller->action = &squad_action;
    }
    controller->action->range = group->movement->range;
    /* owner->count is the squad's size, one to five, from its first
     * waypoint's member_count. group->count above counts waypoints */
    ((EnemyTask *)task)->formation =
        squad_formations[((EnemyTask *)task)->count - 1];
    ((EnemyTask *)task)->chain = 0;
    for (i = 0; i < ((EnemyTask *)task)->count; i++) {
        SquadMember *member = (SquadMember *)create_task_with_arg(
            task, update_squad_member, draw_squad_member, init_squad_member,
            destroy_squad_member, sizeof(SquadMember), allocate_effect_id(),
            (void *)spawn->type, 0);
        member->group = group;
        member->controller = controller;
        member->point.next = 0;
        if (!i) {
            ((EnemyTask *)task)->chain = &member->point;
        }
        if (previous) {
            previous->next = &member->point;
        }
        previous = &member->point;
        previous->index = i;
    }
}
