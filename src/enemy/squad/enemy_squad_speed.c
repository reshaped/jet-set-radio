#include "motion/vector.h"
#include "player/player.h"
#include "enemy/squad/enemy_squad.h"

/* the skater comes head on when its velocity, reversed, lies within 30 degrees
 * of the squad's direction */
#define HEAD_ON_ANGLE 0x1555

void adjust_squad_speed(Task *task, float speed)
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

void pause_squad(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    ChainPoint *member = s->enemy->chain;

    if (s->enemy->type == ENEMY_DOG) {
        return;
    }
    if (s->enemy->leader) {
        if (!(s->enemy->leader->flags & SQUAD_TIMED_BRAKE)) {
            return;
        }
    } else if (s->enemy->timer < s->movement->timeout) {
        return;
    }
    s->enemy->flags |= SQUAD_TIMED_BRAKE;
    s->previous = s->state;
    s->state = SQUAD_PAUSE;
    s->enemy->timer = 0;
    for (; member; member = member->next) {
        member->flags |= SQUAD_TIMED_BRAKE;
    }
}

int mark_squad_head_on(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    Vec3 reverse = s->enemy->player->velocity;
    reverse.x = -reverse.x;
    reverse.y = -reverse.y;
    reverse.z = -reverse.z;
    if (angle_between_vectors(&reverse, &s->direction) < HEAD_ON_ANGLE) {
        s->enemy->flags |= SQUAD_HEAD_ON;
        return 1;
    }
    return 0;
}
