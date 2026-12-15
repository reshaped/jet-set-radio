#include "enemy/ground_probe.h"
#include "enemy/squad/squad_member.h"

#define GROUP(task) ((SquadGroup *)(task))

void check_squad_ground(Task *task)
{
    Vec3 start, end;

    if (GROUP(task)->owner->speed != 0.0F) {
        start = GROUP(task)->owner->position;
        end = GROUP(task)->ground;
        PROBE_GROUND(GROUP(task), start, end, 99);
    } else {
        GROUP(task)->hits = 0;
    }
}
