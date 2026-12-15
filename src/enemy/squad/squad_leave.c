#include "timing.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

void squad_group_leave_vertical(Task *task)
{
    ChainPoint *member;

    switch (GROUP(task)->phase) {
    case 0:
        if (request_squad_mode(task, FORMATION_RAISED)) {
            break;
        }
        ++GROUP(task)->phase;
        /* fall through */
    case 1:
        if (++GROUP(task)->ticks >= GROUP(task)->movement->leave_delay) {
            for (member = GROUP(task)->owner->chain; member;
                 member = member->next) {
                member->flags |= ENEMY_STOP_REQUEST;
            }
            ++GROUP(task)->phase;
        }
        break;
    case 2:
        GROUP(task)->owner->position.y += GROUP(task)->movement->vertical_step;
        break;
    }
}

void squad_group_brake_and_resume(Task *task)
{
    ChainPoint *member;
    unsigned mode;

    switch (GROUP(task)->phase) {
    case 0:
        if (GROUP(task)->owner->speed <
            GROUP(task)->movement->speed_threshold) {
            member = GROUP(task)->owner->chain;
            if (GROUP(task)->owner->flags & FORMATION_LOWERED) {
                mode = STANCE_LOWER_REQUEST;
            } else {
                mode = STANCE_RAISE_REQUEST;
            }
            for (; member; member = member->next) {
                member->flags |= mode;
            }
            ++GROUP(task)->phase;
        } else {
            GROUP(task)->owner->speed -= GROUP(task)->movement->deceleration;
            if (GROUP(task)->owner->speed < 0.0F) {
                GROUP(task)->owner->speed = 0.0F;
            } else {
                move_squad_forward(task);
            }
        }
        break;
    case 1:
        if (GROUP(task)->ticks++ > GROUP(task)->movement->stance_delay) {
            GROUP(task)->state = GROUP(task)->resume_state;
            GROUP(task)->ticks = 0;
            GROUP(task)->phase = 0;
            if (GROUP(task)->owner->flags & FORMATION_LOWERED) {
                GROUP(task)->owner->speed = SQUAD_LOWERED_SPEED;
            }
        } else if (GROUP(task)->owner->speed > 0.0F) {
            move_squad_forward(task);
        }
        break;
    }
}
