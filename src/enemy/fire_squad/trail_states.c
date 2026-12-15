#include "enemy/enemy_groups.h"
#include "enemy/fire_squad/trail.h"

void fire_squad_member_trail_start(Task *task)
{
    FIRE_SQUAD_TRAIL(task)->ticks = 0;
    FIRE_SQUAD_TRAIL(task)->pulse_ticks = 0;
    FIRE_SQUAD_TRAIL(task)->state = FIRE_TRAIL_EXTEND;
    FIRE_SQUAD_TRAIL(task)->timer = 0;
    FIRE_SQUAD_TRAIL(task)->flags = 0;
    FIRE_SQUAD_TRAIL(task)->last = 0;
    FIRE_SQUAD_TRAIL(task)->first = 0;
    FIRE_SQUAD_TRAIL(task)->speeds[0] = 1.5F;
    advance_fire_squad_member_trail(FIRE_SQUAD_TRAIL(task));
    register_fire_squad_member_trail(FIRE_SQUAD_TRAIL(task));
}

#pragma opt_common_subs off
void fire_squad_member_trail_extend(Task *task)
{
    if (FIRE_SQUAD_TRAIL(task)->flags & TRAIL_RETRACTING) {
        FIRE_SQUAD_TRAIL(task)->state = FIRE_TRAIL_RETRACT;
    }
    check_fire_squad_member_trail(FIRE_SQUAD_TRAIL(task));
    if (!(FIRE_SQUAD_TRAIL(task)->flags & (TRAIL_HIT | TRAIL_BLOCKED)) &&
        FIRE_SQUAD_TRAIL(task)->last < FIRE_SQUAD_SAMPLES - 1) {
        ++FIRE_SQUAD_TRAIL(task)->last;
    }
    advance_fire_squad_member_trail(FIRE_SQUAD_TRAIL(task));
    if (FIRE_SQUAD_TRAIL(task)->ticks++ >=
        FIRE_SQUAD_TRAIL(task)->source->duration) {
        FIRE_SQUAD_TRAIL(task)->state = FIRE_TRAIL_RETRACT;
        FIRE_SQUAD_TRAIL(task)->flags |= TRAIL_RETRACTING;
    }
    register_fire_squad_member_trail(FIRE_SQUAD_TRAIL(task));
}

#pragma opt_common_subs on
void fire_squad_member_trail_retract(Task *task)
{
    if (++FIRE_SQUAD_TRAIL(task)->first >= --FIRE_SQUAD_TRAIL(task)->last) {
        FIRE_SQUAD_TRAIL(task)->state = FIRE_TRAIL_FINISH;
    }
    advance_fire_squad_member_trail(FIRE_SQUAD_TRAIL(task));
}

void fire_squad_member_trail_finish(Task *task)
{
    FIRE_SQUAD_TRAIL(task)->flags |= TRAIL_FINISHED;
}
