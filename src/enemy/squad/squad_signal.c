#include "enemy/squad/enemy_squads.h"
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

void squad_group_signal_chain(Task *task)
{
    ChainPoint *member;

    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_LOWERED)) {
            break;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        for (member = GROUP(task)->owner->chain; member;
             member = member->next) {
            member->flags |= FORMATION_SIGNAL;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 2:
        if (advance_squad_route(task)) {
            choose_squad_waypoint(task);
            if (!(GROUP(task)->owner->flags & FORMATION_SIGNAL)) {
                GROUP(task)->state = FORMATION_SELECT_ACTION;
            }
        }
        break;
    }
}

void squad_group_signal_mode(Task *task)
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
            GROUP(task)->state = FORMATION_TRACK_TARGET;
        }
        break;
    }
}
