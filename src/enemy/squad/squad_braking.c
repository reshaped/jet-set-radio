#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

void calculate_squad_braking(Task *task)
{
#ifdef NONMATCHING
    unsigned ticks = braking_ticks(GROUP(task)->owner->speed,
                                   SQUAD_WAYPOINT_SPEED(GROUP(task)),
                                   GROUP(task)->movement->deceleration);
#else
    unsigned ticks =
        ceil((GROUP(task)->owner->speed - SQUAD_WAYPOINT_SPEED(GROUP(task))) /
             GROUP(task)->movement->deceleration);
#endif
    GROUP(task)->braking_distance =
        (GROUP(task)->owner->speed -
         GROUP(task)->movement->deceleration * 0.5F * (ticks + 1)) *
        (ticks + 1);
    GROUP(task)->braking_ticks = ticks + 1;
}
