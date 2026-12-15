#include <assert.h>
#include "enemy/tank/effect.h"
#include "collision/contact.h"

/* a shot still in flight deletes itself once its age passes FLIGHT_TICKS.
 * the test builds without JGR_PAL50, which would make it 50 */
#define FLIGHT_TICKS 60

static TankEffect effect;
static Segment segment;
static Hit line, body;
static SegmentHit hit;
static Vec3 before;
static int calls, deleted, spawned, tick;

static void same(Vec3 a, Vec3 b)
{
    assert(a.x == b.x && a.y == b.y && a.z == b.z);
}

void register_segment(Segment *object, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(object == &segment && start != end && end == &effect.position);
    assert(hits == &effect.segment_hits && !*hits && id == 421 && mask == 3);
    assert(effect.ticks == tick && !deleted &&
           effect.state == TANK_EFFECT_FLIGHT);
    same(*start, before);
    same(*end, (Vec3){before.x + 2, before.y - 4, before.z + 1});
    ++calls;
}

void create_enemy_impact_effect(Vec3 *position, int type)
{
    assert(position == &effect.position && type == 3 && !deleted);
    ++spawned;
}

void delete_task(Task *task)
{
    assert(task == &effect.task && !deleted);
    /* a shot in TANK_EFFECT_IMPACT is deleted after its impact effect spawns.
     * a shot still in flight is deleted only once it times out */
    if (effect.state == TANK_EFFECT_IMPACT) {
        assert(spawned == 1);
    } else {
        assert(effect.ticks == FLIGHT_TICKS + 2 && calls == FLIGHT_TICKS + 2 &&
               !spawned);
    }
    ++deleted;
}

static void reset(void)
{
    effect = (TankEffect){0};
    effect.task.id = 421;
    effect.position = (Vec3){11, 23, -37};
    effect.direction = (Vec3){1, -2, 0.5F};
    effect.speed = 2;
    effect.state = TANK_EFFECT_FLIGHT;
    effect.segment = &segment;
    calls = spawned = deleted = 0;
}

static void impact(int on_line, int on_body)
{
    /* a contact ends the flight before the shot moves or ages, even past
     * FLIGHT_TICKS */
    reset();
    effect.ticks = FLIGHT_TICKS + 1;
    before = effect.position;
    line.data = &hit;
    hit.point = (Vec3){-2, 4, 9};
    if (on_line) {
        effect.segment_hits = &line;
    }
    if (on_body) {
        effect.body_hits = &body;
    }
    update_tank_effect_flight(&effect.task);
    assert(effect.state == TANK_EFFECT_IMPACT &&
           effect.ticks == FLIGHT_TICKS + 1 && !calls && !deleted && !spawned);
    same(effect.position, on_line ? hit.point : before);
    finish_tank_effect(&effect.task);
    assert(spawned == 1 && deleted == 1);
}

int main(void)
{
    impact(0, 1);
    impact(1, 0);
    impact(1, 1);

    reset();
    for (tick = 0; tick <= FLIGHT_TICKS + 1; ++tick) {
        before = effect.position;
        update_tank_effect_flight(&effect.task);
        assert(calls == tick + 1 && effect.ticks == tick + 1);
        assert(effect.state == TANK_EFFECT_FLIGHT &&
               deleted == (tick > FLIGHT_TICKS) && !spawned);
    }
    return 0;
}
