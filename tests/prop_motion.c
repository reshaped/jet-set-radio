#include <assert.h>
#include "stages/knock_prop.h"
#include "stages/flying_prop.h"
#include "collision/contact.h"

int attract_playback;
static SoundEffect sound;
static int prepared, plays, moves, stops, removed;

#ifdef TEST_FLY
static FlyingProp prop;
static int advances, randoms;
static Motion motion;
#define update() update_flying_prop(&prop.task)

int rand(void)
{
    return (randoms++ % 3) * 8192;
}

void advance_effect_motion(EffectMotion *effect)
{
    assert(effect == &prop.effect && prepared == advances);
    ++advances;
}

void prepare_flying_prop(FlyingProp *p)
{
    assert(p == &prop);
    ++prepared;
    assert(prepared == advances);
}
#else
static KnockProp prop;
#define update() update_knock_prop(&prop)

void prepare_knock_prop(KnockProp *p)
{
    assert(p == &prop);
    ++prepared;
}
#endif

SoundEffect *play_effect(int type, Task *task, Vec3 *source, int bank, int id,
                         int channel)
{
    assert(!attract_playback && !prop.state && !prop.timer);
    assert(!type && task == &prop.task && source == &prop.position);
    assert(bank == 16 && id == 25 && channel == -1);
    ++plays;
    return &sound;
}

void position_effect(SoundEffect *s, Vec3 *pos)
{
    assert(s == &sound && pos == &prop.position && !s->finished);
    ++moves;
}

void delete_task(Task *task)
{
    if (task == &prop.task) {
        ++removed;
    } else {
        assert(task == &sound.task && sound.finished);
        ++stops;
    }
}

int main(void)
{
    PairHit pair = {0};
    Hit hit = {0};
    int i;

#ifdef TEST_FLY
    prop.motion = &motion;
    motion.frames = 3;
#endif
    prop.sound_id = 25;
    prop.timer = 99;
    update();
    assert(!prop.state && prepared == 1 && !plays);
#ifdef TEST_FLY
    assert(prop.frame == 1);
#endif
    prop.hits = &hit;
    hit.data = &pair;
    hit.id = 105;
    update();
#ifdef TEST_FLY
    assert(prop.state == 1 && prop.frame == 0 && !randoms);
    prop.state = 0;
#else
    assert(!prop.state);
#endif
    assert(prop.timer == 99 && !plays);
    hit.id = 106;
    pair.other_speed = 5;
    pair.other_direction.x = -1;
    pair.other_direction.z = 0.5F;
    update();
    assert(prop.state == 1 && !prop.timer && plays == 1 && prepared == 3);
    assert(prop.velocity.x == -6 && prop.velocity.z == 3);
#ifdef TEST_FLY
    assert(prop.velocity.y == 3 && randoms == 3 && !moves);
    assert(!prop.spin.x && prop.spin.y == 200 && prop.spin.z == 500);
#else
    assert(prop.velocity.y == 0 && prop.sound == &sound && moves == 1);
    assert(prop.spin.x == 300 && prop.spin.y == 400 && prop.spin.z == 500);
#endif
    update();
    assert(prop.position.x == -6 && prop.position.y == prop.velocity.y &&
           prop.position.z == 3);
    assert(prop.rotation.y == prop.spin.y && prop.rotation.z == 500);
#ifdef TEST_FLY
    assert(prop.timer == 2 && prop.velocity.y == 3.0F - 0.098F);
    for (i = 1; i < 44; ++i) {
        update();
    }
    assert(!removed && prop.timer == 88);
    update();
    assert(removed == 1 && prop.timer == 90 && advances == 48 &&
           prepared == 48);
#else
    assert(prop.timer == 1 && prop.velocity.y == -0.098F && moves == 2);
    sound.finished = 1;
    for (i = 1; i < 30; ++i) {
        update();
    }
    assert(!prop.sound && stops == 1 && prop.timer == 30 && prop.state == 1);
    update();
    assert(prop.state == 2 && prop.timer == 31 && prepared == 34 && !removed);
    update();
    assert(removed == 1 && prepared == 34);
#endif
    prop.state = 0;
    attract_playback = 1;
    update();
    assert(plays == 1 && prop.state == 1 && !prop.timer);
#ifndef TEST_FLY
    prop.state = 0;
    attract_playback = 0;
    prop.sound_id = -1;
    update();
    assert(plays == 1 && prop.state == 1 && !prop.sound);
#endif
    return 0;
}
