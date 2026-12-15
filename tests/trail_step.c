#include <assert.h>

#if defined(TEST_MEMBER)
#include "enemy/fire_squad/trail.h"
static FireSquadTrail trail;
static FireSquadSource emitter;
static float rates[] = {0, 0.25F};
#define ADVANCE advance_fire_squad_member_trail
#elif defined(TEST_SCRIPT)
#include "event/script_trail.h"
static ScriptTrail trail;
static TrailSource emitter;
#define ADVANCE step_script_trail
#else
#include "enemy/final/stagelast_trail.h"
static Trail trail;
static TrailSource emitter;
#define ADVANCE update_trail_segments
#endif

#define SIXTH_TURN 0x2aaa

static Vec3 position = {1, 2, 3}, target = {4, 6, 8};

void aim_toward_vector(Angles *angles, Vec3 *delta, int limit)
{
    assert(angles == &trail.angles && limit == SIXTH_TURN);
    assert(delta->x == 3 && delta->y == 4 && delta->z == 5);
}

void angles_to_vector(Angles *angles, Vec3 *direction)
{
    assert(angles == &trail.angles && direction == trail.directions);
    *direction = (Vec3){1, -1, 2};
}

int main(void)
{
    const int last = sizeof(trail.points) / sizeof(trail.points[0]) - 1;
    int i;
    emitter.position = &position;
    emitter.target = &target;
    trail.source = &emitter;
#ifdef TEST_MEMBER
    trail.rates = rates;
#endif
    trail.last = last;
    /* the speeds stay zero, so no point advances along its direction. the step
     * copies each sample up one index, then rebuilds sample 0 from the source
     */
    for (i = 0; i <= last; ++i) {
        trail.points[i] = (Vec3){i, i + 10, i + 20};
        trail.directions[i] = (Vec3){-i, i + 30, i + 40};
        trail.scales[i] = i + 50;
    }
    ADVANCE(&trail);
    assert(trail.points[0].x == 1 && trail.points[0].y == 2 &&
           trail.points[0].z == 3);
    assert(trail.directions[0].x == 3 && trail.directions[0].y == -3 &&
           trail.directions[0].z == 6);
    for (i = 1; i <= last; ++i) {
        int prior = i - 1;
        Vec3 point = trail.points[i];
        Vec3 direction = trail.directions[i];
        assert(point.x == prior && point.y == prior + 10 &&
               point.z == prior + 20);
        assert(direction.x == -prior && direction.y == prior + 30 &&
               direction.z == prior + 40);
        assert(trail.scales[i] == prior + 50);
    }
    return 0;
}
