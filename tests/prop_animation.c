#include <assert.h>
#include "stages/animated_prop.h"
#include "stages/shibuya/motion_prop.h"
#include "stages/shibuya/track.h"
#include "stages/kogane/once.h"

int attract_playback;

static SoundEffect sound;
static Task *owner;
static Vec3 *source;
static int bank, starts, moves, stops, removed, prepared, play_fails;
static Motion motion;
static Hit hit;

static void setup(Task *task, Vec3 *position, int expected_bank)
{
    owner = task;
    source = position;
    bank = expected_bank;
    starts = moves = stops = removed = prepared = play_fails = 0;
    sound.finished = 0;
    hit.id = TASK_PLAYER;
    motion.frames = 3;
    attract_playback = 0;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int group,
                         int id, int channel)
{
    assert(type == 0 && parent == owner && position == source);
    assert(group == bank && id == 32 && channel == -1 && !attract_playback);
    ++starts;
    return play_fails ? 0 : &sound;
}

void position_effect(SoundEffect *effect, Vec3 *position)
{
    assert(effect == &sound && !effect->finished && position == source);
    ++moves;
}

void delete_task(Task *task)
{
    if (task == &sound.task) {
        assert(sound.finished);
        ++stops;
    } else {
        assert(task == owner);
        ++removed;
    }
}

void prepare_animated_prop(AnimatedProp *p)
{
    assert(&p->task == owner);
    ++prepared;
}
void prepare_stage1_motion_prop(Stage1MotionProp *p)
{
    assert(&p->task == owner);
    ++prepared;
}
void prepare_once_prop(OnceProp *p)
{
    assert(&p->task == owner);
    ++prepared;
}

static void test_animated(void)
{
    AnimatedProp p = {0};
    setup(&p.task, &p.position, 23);
    p.sound_bank = 23;
    p.sound_id = 32;
    p.motion = &motion;
    p.frame = 7;
    /* only the skater's hit starts the motion. a sound still playing isn't
     * started again when the motion restarts */
    update_animated_prop(&p);
    assert(p.state == HIT_MOTION_IDLE && p.frame == 7 && !starts);
    p.hits = &hit;
    hit.id = TASK_PLAYER - 1;
    update_animated_prop(&p);
    assert(p.state == HIT_MOTION_IDLE && !starts);
    hit.id = TASK_PLAYER;
    update_animated_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && !p.frame && p.sound == &sound &&
           moves == 1 && starts == 1);
    update_animated_prop(&p);
    update_animated_prop(&p);
    assert(p.frame == 2 && p.state == HIT_MOTION_PLAY);
    update_animated_prop(&p);
    assert(!p.frame && p.state == HIT_MOTION_IDLE && moves == 4 &&
           prepared == 6);
    update_animated_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && starts == 1 && moves == 5);
    sound.finished = 1;
    update_animated_prop(&p);
    assert(stops == 1 && !p.sound && moves == 5 && !removed);
}

static void test_motion(void)
{
    Stage1MotionProp p = {0};
    setup(&p.task, &p.position, BANK_STAGE_MIDI);
    p.motion = &motion;
    p.hits = &hit;
    p.sound_id = 32;
    /* the motion starts with no sound during attract playback, without a
     * sound ID, and when play_effect fails */
    attract_playback = 1;
    update_stage1_motion_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && !p.sound && !starts);
    attract_playback = 0;
    p.state = HIT_MOTION_IDLE;
    p.sound_id = -1;
    update_stage1_motion_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && !p.sound && !starts);
    p.state = HIT_MOTION_IDLE;
    p.sound_id = 32;
    play_fails = 1;
    update_stage1_motion_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && !p.sound && starts == 1 && !moves);
    p.state = HIT_MOTION_IDLE;
    play_fails = 0;
    update_stage1_motion_prop(&p);
    assert(starts == 2 && moves == 1 && p.sound == &sound);
    p.frame = 2;
    update_stage1_motion_prop(&p);
    assert(p.state == HIT_MOTION_IDLE && !p.frame && moves == 2 &&
           prepared == 5);
}

static Vec3 velocity;
static int angle_calls;

Vec3 *get_stage_velocity(void)
{
    return &velocity;
}

int game_angle(float z, float negative_x)
{
    assert(z == velocity.z && negative_x == -velocity.x);
    ++angle_calls;
    return 1234;
}

void prepare_stage1_track(DirectionalProp *prop)
{
    assert(&prop->task == owner);
    ++prepared;
}

static void test_track(void)
{
    DirectionalProp p = {0};
    KeyMotion track = {0};
    setup(&p.task, &p.position, BANK_STAGE_SHOT);
    velocity.x = -3;
    velocity.z = 7;
    p.rotation.y = 99;
    p.track = &track;
    track.frames = 4;
    p.frame = 8;
    p.sound_id = 32;
    p.hits = &hit;
    hit.id = TASK_PLAYER - 1;
    update_stage1_track(&p);
    assert(!angle_calls && !starts && p.state == HIT_MOTION_IDLE &&
           p.rotation.y == 99 && p.frame == 8);
    hit.id = TASK_PLAYER;
    update_stage1_track(&p);
    assert(angle_calls == 1 && p.rotation.y == 1234 &&
           p.state == HIT_MOTION_PLAY && !p.frame);
    assert(p.sound == &sound && starts == 1 && moves == 1);
    p.frame = 2;
    update_stage1_track(&p);
    assert(p.state == HIT_MOTION_PLAY && p.frame == 3 && moves == 2);
    sound.finished = 1;
    update_stage1_track(&p);
    assert(p.state == HIT_MOTION_IDLE && !p.frame && !p.sound && stops == 1);
    assert(angle_calls == 1 && prepared == 4 && !removed);

    /* during attract playback, a hit still turns the prop and starts its
     * track, but plays no sound */
    attract_playback = 1;
    update_stage1_track(&p);
    assert(angle_calls == 2 && starts == 1 && !p.sound);
    /* a key motion's frame count is 32 bits wide. a track of 65538 frames
     * plays through frame 65537 */
    track.frames = 65538;
    p.frame = 65536;
    update_stage1_track(&p);
    assert(p.state == HIT_MOTION_PLAY && p.frame == 65537);
    update_stage1_track(&p);
    assert(p.state == HIT_MOTION_IDLE && !p.frame);
}

static void test_once(void)
{
    OnceProp p = {0};
    setup(&p.task, &p.position, BANK_STAGE_SHOT);
    p.motion = &motion;
    p.hits = &hit;
    /* any hit starts a once prop, not only the skater's. it plays its motion
     * once at its own speed, then holds the last frame until removed */
    hit.id = 42;
    p.sound_id = 32;
    p.speed = 1.5F;
    p.frame = 0.5F;
    update_once_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && p.frame == 0.5F && starts == 1 &&
           moves == 1);
    update_once_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && p.frame == 2);
    update_once_prop(&p);
    assert(p.state == HIT_MOTION_HOLD && p.frame == 2 && moves == 3);
    sound.finished = 1;
    update_once_prop(&p);
    assert(p.state == HIT_MOTION_HOLD && p.frame == 2 && prepared == 4 &&
           stops == 1 && !p.sound);
    p.state = HIT_MOTION_REMOVE;
    update_once_prop(&p);
    assert(removed == 1 && prepared == 4);

    /* a motion's frame count is an unsigned 16 bits. 0x8002 frames is 32770,
     * so the prop holds on frame 32769 */
    motion.frames = 0x8002;
    p.state = HIT_MOTION_PLAY;
    p.frame = 32767;
    update_once_prop(&p);
    assert(p.state == HIT_MOTION_PLAY && p.frame == 32768.5F);
    update_once_prop(&p);
    assert(p.state == HIT_MOTION_HOLD && p.frame == 32769);
}

int main(void)
{
    test_animated();
    test_motion();
    test_track();
    test_once();
    return 0;
}
