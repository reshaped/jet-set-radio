#include "task/trail.h"

Trail *trails;
Trail *retired_trails;
TrailStrip *detached_strips;
int clear_trails;

void init_trail_queue(void)
{
    trails = 0;
    retired_trails = 0;
    detached_strips = 0;
}

void request_trail_clear(void)
{
    clear_trails = 1;
}

static inline void free_trail(Trail *trail)
{
    if (trail->strip) {
#ifdef NONMATCHING
        /* the port first puts the strip on detached_strips. free_trail_strip's
         * unlink then takes off only the strip */
        detach_trail_strip(trail->strip);
        free_trail_strip(trail->strip);
        trail->strip = 0;
#else
        /* @bug the strip is still the trail's, with null links, so
         * free_trail_strip's unlink sets detached_strips to null. every strip
         * fading there is lost, neither drawn nor freed */
        free_trail_strip(trail->strip);
#endif
    }
    REMOVE_TRAIL(retired_trails, trail);
    syFree(trail);
}

void begin_trail_frame(void)
{
    Trail *trail, *next;
    for (trail = trails; trail; trail = trail->next) {
        trail->updated = 0;
#ifdef NONMATCHING
        trail->tip_ready = 0;
#endif
    }
    for (trail = retired_trails; trail; trail = next) {
        next = trail->next;
        if (trail->lifetime > 0) {
            --trail->lifetime;
        } else {
            free_trail(trail);
        }
    }
    clear_trails = 0;
}

void free_retired_trails(void)
{
    Trail *trail, *next;
    for (trail = retired_trails; trail; trail = next) {
        next = trail->next;
        free_trail(trail);
    }
}
