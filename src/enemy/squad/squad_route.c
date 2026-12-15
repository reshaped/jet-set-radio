#include "enemy/squad/enemy_squads.h"
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

void squad_group_follow_route(Task *task)
{
    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_LOWERED)) {
            break;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        if (advance_squad_route(task)) {
            choose_squad_waypoint(task);
            GROUP(task)->state = FORMATION_SELECT_ACTION;
        }
        break;
    }
}

void squad_group_follow_flagged_route(Task *task)
{
    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_LOWERED)) {
            break;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        if (GROUP(task)->owner->flags & FORMATION_ALLOW_ATTACK) {
            GROUP(task)->owner->flags |= ENEMY_ATTACK_REQUEST;
        }
        ++GROUP(task)->phase;
        break;
    case 2:
        if (advance_squad_route(task)) {
            choose_squad_waypoint(task);
            GROUP(task)->state = FORMATION_SELECT_ACTION;
            GROUP(task)->owner->flags &= ~ENEMY_ATTACK_REQUEST;
        }
        break;
    }
}

void squad_group_follow_timed_route(Task *task)
{
    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_LOWERED)) {
            break;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        if (advance_squad_route(task)) {
            choose_squad_waypoint(task);
        }
        if (++GROUP(task)->ticks > GROUP(task)->movement->follow_ticks) {
            GROUP(task)->state = FORMATION_SELECT_ACTION;
        }
        break;
    }
}
