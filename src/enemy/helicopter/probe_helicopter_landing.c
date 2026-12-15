#include "enemy/ground_probe.h"
#include "enemy/helicopter/helicopter.h"

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void probe_helicopter_landing(Helicopter *v)
{
    Vec3 start, end;

    start = v->enemy->position;
    end = v->next_position;
    PROBE_GROUND(v, start, end, 1);
}
