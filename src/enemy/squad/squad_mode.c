#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

int request_squad_mode(Task *task, unsigned mode)
{
    if (!(GROUP(task)->owner->flags & mode)) {
        GROUP(task)->resume_state = GROUP(task)->state;
        GROUP(task)->state = FORMATION_BRAKE_AND_RESUME;
        if (mode == FORMATION_RAISED) {
            GROUP(task)->owner->flags &= ~FORMATION_LOWERED;
            GROUP(task)->owner->flags |= FORMATION_RAISED;
        } else {
            GROUP(task)->owner->flags &= ~FORMATION_RAISED;
            GROUP(task)->owner->flags |= FORMATION_LOWERED;
        }
        return 1;
    }
    return 0;
}
