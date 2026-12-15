#include "enemy/ground_probe.h"
#include "enemy/helicopter/helicopter.h"

/* how far past next_position the probe reaches along the heading */
#define AHEAD_REACH 45

void probe_helicopter_ahead(Helicopter *v)
{
    Vec3 start, end;

    start = v->enemy->position;
    end = v->next_position;
    start.y += HELICOPTER_PROBE_RISE;
    end.y -= HELICOPTER_PROBE_DROP;
    /* velocity is the unit heading approach_helicopter_landing has just set.
     * end takes the x and z of a further AHEAD_REACH units along it */
    end.x += v->velocity.x * AHEAD_REACH;
    end.z += v->velocity.z * AHEAD_REACH;
    PROBE_OFFSET_GROUND(v, start, end);
}
