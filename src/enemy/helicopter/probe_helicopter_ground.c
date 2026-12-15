#include "enemy/ground_probe.h"
#include "enemy/helicopter/helicopter.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void probe_helicopter_ground(Helicopter *v)
{
    Vec3 start, end;

    /* at speed 0 no probe is registered, so the next
     * accept_helicopter_ground finds no hit and sets ENEMY_AIRBORNE */
    if (v->enemy->speed != 0) {
        start = v->enemy->position;
        end = v->next_position;
        start.y += HELICOPTER_PROBE_RISE;
        end.y -= HELICOPTER_PROBE_DROP;
        PROBE_OFFSET_GROUND(v, start, end);
    }
}
