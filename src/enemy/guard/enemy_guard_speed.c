#include "enemy/guard/enemy_guard.h"

void adjust_guard_speed(Task *task, float speed)
{
    SquadTask *s = (SquadTask *)task;

    if (s->enemy->speed < speed) {
        s->enemy->speed += s->movement->acceleration;
        if (s->enemy->speed > speed) {
            s->enemy->speed = speed;
        }
    }
    if (s->enemy->leader) {
        if (s->enemy->flags & ENEMY_MATCH_LEADER) {
            s->enemy->speed = s->enemy->leader->speed;
        } else {
            s->enemy->speed += s->movement->acceleration;
            if (s->enemy->speed > speed + s->movement->speed_change) {
                s->enemy->speed = speed + s->movement->speed_change;
            }
        }
    }
}

void pause_guard_on_timeout(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    ChainPoint *member = s->enemy->chain;

    if (s->enemy->timer < s->movement->timeout) {
        return;
    }
    s->enemy->flags |= SQUAD_TIMED_BRAKE;
    s->previous = s->state;
    s->state = GUARD_PAUSE;
    s->enemy->timer = 0;
    for (; member; member = member->next) {
        member->flags |= SQUAD_TIMED_BRAKE;
    }
}
