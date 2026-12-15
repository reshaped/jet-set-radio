#include <assert.h>
#include <limits.h>

#ifdef TEST_MEMBER
#include "enemy/fire_squad/trail.h"
static FireSquadTrail trail;
static FireSquadSource emitter;
static float rates[] = {0, 0.25F};
#define SAMPLES FIRE_SQUAD_SAMPLES
#define REGISTER_TRAIL register_fire_squad_member_trail
#define STEP rates[1]
#define BASE_SCALE rates[1]
#else
#include "enemy/final/stagelast_trail.h"
static Trail trail;
static TrailSource emitter;
#define SAMPLES TRAIL_COUNT
#define REGISTER_TRAIL register_trail_bodies
#define STEP 0.6F
#define BASE_SCALE 2.5F
#endif

#define TRAIL_ID 21
/* the first timer value at which REGISTER_TRAIL calls register_segment */
#define SEGMENT_START 3

static Vec3 source_position;
static Segment segment;
static CollisionBody bodies[SAMPLES];
static int index_now, phase, segments;
static float scale;

int njPushMatrixEx(void)
{
    assert(phase == 0 && index_now >= trail.first && index_now <= trail.last);
    phase = 1;
    return 1;
}

void njTranslateEx(Vec3 *point)
{
    assert(phase == 1 && point == &trail.points[index_now]);
    phase = 2;
}

void scale_matrix(float x, float y, float z)
{
    float size = scale * (index_now + 1);
    assert(phase == 2 && x == size && y == size && z == size);
    phase = 3;
}

void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *point)
{
    assert(phase == 3 && id == TRAIL_ID && !motion && !frame && !point);
    assert(body == &bodies[index_now] && hits == &trail.hits[index_now]);
    phase = 4;
}

int njPopMatrixEx(void)
{
    assert(phase == 4);
    scale -= STEP;
    --index_now;
    phase = 0;
    return 1;
}

void register_segment(Segment *s, Vec3 *start, Vec3 *end, Hit **hits, int id,
                      int mask)
{
    assert(!phase && index_now < trail.first && id == TRAIL_ID && mask == 3);
    assert(s == &segment && start == &source_position &&
           end == &trail.points[trail.last]);
    assert(hits == &trail.segment_hit && trail.timer >= SEGMENT_START);
    ++segments;
}

static void check(int first, int last)
{
    unsigned tick;
    trail.first = first;
    trail.last = last;
    trail.timer = UINT_MAX;
    segments = 0;
    /* each call increments the timer before it compares the timer with
     * SEGMENT_START. the timer starts at UINT_MAX, so the first call wraps it
     * to 0 */
    for (tick = 0; tick <= 4; ++tick) {
        scale = last * STEP + BASE_SCALE;
        index_now = last;
        REGISTER_TRAIL(&trail);
        assert(index_now == (first > last ? last : first - 1) && !phase);
        assert(trail.timer == tick &&
               segments ==
                   (tick >= SEGMENT_START ? (int)tick - SEGMENT_START + 1 : 0));
    }
}

int main(void)
{
    int first, last;
    emitter.position = &source_position;
    trail.source = &emitter;
    trail.task.id = TRAIL_ID;
    trail.segment = &segment;
#ifdef TEST_MEMBER
    trail.rates = rates;
#endif
    for (last = 0; last < SAMPLES; ++last) {
        trail.scales[last] = last + 1;
        trail.bodies[last] = &bodies[last];
        for (first = 0; first < SAMPLES; ++first) {
            check(first, last);
        }
    }
    return 0;
}
