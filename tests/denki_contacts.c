#include <assert.h>
#include "enemy/denki/child.h"

static DenkiWave wave;
static Player player;
static Segment segment;
static CollisionBody body;
static Hit ground, contact;
static float distance;
static int step;

Task *find_task(int id)
{
    assert(++step == 1 && id == TASK_PLAYER);
    return &player.task;
}

void angles_to_vector(Angles *angles, Vec3 *out)
{
    assert(++step == 2 && angles == &wave.rotation);
    *out = (Vec3){0.36F, -0.72F, -0.54F};
}

static int near_value(float value, float expected)
{
    return value > expected - 0.00001F && value < expected + 0.00001F;
}

void register_segment(Segment *s, Vec3 *start, Vec3 *end, Hit **hits, int id,
                      int mask)
{
    assert(++step == 3 && s == &segment && hits == &wave.ground);
    assert(id == wave.task.id && mask == 4);
    assert(start->x == 3 && start->y == 16 && start->z == 7);
    assert(near_value(end->x, 5) && near_value(end->y, 4) &&
           near_value(end->z, 4));
    *hits = &ground;
}

float njDistanceP2P(Vec3 *from, Vec3 *to)
{
    assert(++step == 4 && from == &wave.position && to == &player.position);
    assert(from->x == 3 && from->y == 11 && from->z == 7);
    return distance;
}

void register_body_motion(CollisionBody *b, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(++step == 5 && distance < DENKI_CONTACT_DISTANCE && b == &body);
    assert(!motion && frame == 0 && !points && hits == &wave.hits &&
           id == wave.task.id);
    *hits = &contact;
}

void refresh_body_position(CollisionBody *b)
{
    assert(++step == 5 && distance >= DENKI_CONTACT_DISTANCE &&
           distance < DENKI_REFRESH_DISTANCE && b == &body);
}

int main(void)
{
    static const float distances[] = {49.99F, 50, 69.99F, 70, 91};
    unsigned i;

    wave.body = &body;
    wave.segment = &segment;
    wave.position = (Vec3){3, 11, 7};
    wave.task.id = 2315;
    wave.flags = 0x121;
    for (i = 0; i < sizeof(distances) / sizeof(distances[0]); ++i) {
        step = 0;
        wave.ground = wave.hits = 0;
        distance = distances[i];
        register_denki_wave_contacts(&wave);
        assert(step == (distance < DENKI_REFRESH_DISTANCE ? 5 : 4));
        assert(wave.ground == &ground && wave.flags == 0x121 &&
               wave.task.id == 2315);
        assert(wave.hits == (distance < DENKI_CONTACT_DISTANCE ? &contact : 0));
    }
    return 0;
}
