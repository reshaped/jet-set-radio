#include "player/player.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "enemy/squad/squad_member.h"
#include "stages/group.h"

#define GROUP(task) ((SquadGroup *)(task))
#define PLAYER(task) (GROUP(task)->owner->player)

int squad_player_in_range(Task *task)
{
    if (njDistanceP2P(&GROUP(task)->owner->position, &PLAYER(task)->position) <=
        GROUP(task)->movement->range) {
        GROUP(task)->owner->flags |= FORMATION_PLAYER_IN_RANGE;
        return 1;
    }
    GROUP(task)->owner->flags &= ~FORMATION_PLAYER_IN_RANGE;
    return 0;
}

int squad_player_moving_forward(Task *task)
{
    Vec3 delta, forward;
    delta = PLAYER(task)->position;

    if (delta.x == 0.0F && delta.y == 0.0F && delta.z == 0.0F) {
        return 1;
    }
    njSubVector(&delta, &GROUP(task)->owner->position);
    angles_to_vector(&GROUP(task)->owner->rotation, &forward);
    if (vector_dot(&delta, &forward) < 0.0F) {
        GROUP(task)->player_ahead = 0;
    } else {
        GROUP(task)->player_ahead = 1;
    }
    if (vector_dot(&forward, &PLAYER(task)->velocity) < 0.0F) {
        return 0;
    }
    return 1;
}
