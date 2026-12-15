#include <assert.h>
#include "stages/shibuya/turn_prop.h"
#include "stages/kogane/once.h"
#include "collision/contact.h"

int attract_playback;
static Motion motion;
static Hit hit;
static SoundEffect sound;
static int step, prepared, plays, moves, stops, removed, transforms;
static Vec3 velocity;
static float speed;

#ifdef TEST_TURN
static TurnProp prop;
Vec3 stage1_turn_axis = {-1, 0, 0};
#define AXIS stage1_turn_axis
#define update update_turn_prop
void prepare_turn_prop(TurnProp *p)
#else
static OnceProp prop;
Vec3 stage2_mirror_axis = {1, 0, 0};
#define AXIS stage2_mirror_axis
#define update update_mirror_prop
void update_mirror_prop(OnceProp *p);
void prepare_mirror_prop(OnceProp *p)
#endif
{
    assert(!step && p == &prop);
    ++prepared;
}

float get_stage_speed(void)
{
    return speed;
}
Vec3 *get_stage_velocity(void)
{
    return &velocity;
}
float njCos(int angle)
{
    assert(angle == 0x1555);
    return 0.5F;
}
int njPushMatrix(float (*m)[16])
{
    assert(!step && !m);
    step = 1;
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    assert(step == 1 && !m);
    step = 2;
}
void rotate_y(int angle)
{
    assert(step == 2 && angle == prop.rotation.y);
    step = 3;
}
void transform_vector(Vec3 *v, Vec3 *out)
{
    assert(step == 3 && v != &AXIS && v->x == AXIS.x && v->y == 0 && v->z == 0);
    out->x = 0.6F;
    out->y = 0;
    out->z = 0.8F;
    ++transforms;
    step = 4;
}

int njPopMatrix(unsigned count)
{
    assert(step == 4 && count == 1);
    step = 0;
    return 1;
}

SoundEffect *play_effect(int type, Task *task, Vec3 *source, int bank, int id,
                         int channel)
{
    assert(!step && !attract_playback && prop.state == HIT_MOTION_IDLE &&
           !prop.frame);
    assert(!type && task == &prop.task && source == &prop.position);
    assert(bank == BANK_STAGE_SHOT && id == 25 && channel == -1);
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
    CapsuleHit contact = {0};
    prop.motion = &motion;
    motion.frames = 3;
    prop.frame = 11;
    prop.sound_id = 25;
    prop.rotation.y = 897;
    update(&prop);
    assert(prop.state == HIT_MOTION_IDLE && !transforms && !plays &&
           prop.frame == 11 && prepared == 1);
    hit.id = TASK_PLAYER - 1;
    hit.data = &contact;
    prop.hits = &hit;
#ifdef TEST_TURN
    /* a turn starts only on the skater's hit, at a speed over 0.75. the hit
     * must also come in sideways. the size of the velocity's cross product
     * with the facing must exceed |njCos(0x1555)|, which the stub makes 0.5 */
    speed = 1;
    update(&prop);
    assert(prop.state == HIT_MOTION_IDLE && !transforms);
    hit.id = TASK_PLAYER;
    speed = 0.75F;
    update(&prop);
    assert(prop.state == HIT_MOTION_IDLE && !transforms);
    speed = 1;
    velocity.x = 0.25F;
    update(&prop);
    assert(prop.state == HIT_MOTION_IDLE && transforms == 1 && !plays);
    velocity.x = 1;
    update(&prop);
    assert(prop.state == HIT_MOTION_PLAY && !prop.frame && prop.scale == 1 &&
           plays == 1 && moves == 1);
    update(&prop);
    update(&prop);
    assert(prop.state == HIT_MOTION_PLAY && prop.frame == 2 && moves == 3);
    sound.finished = 1;
    update(&prop);
    assert(prop.state == HIT_MOTION_IDLE && !prop.frame && !prop.sound &&
           stops == 1 && prepared == 8);
#else
    /* a mirror takes any hit. its Z scale becomes 1 or -1 by which side of
     * its facing the contact's normal points to. it then plays its motion
     * once and holds the last frame */
    prop.speed = 1.5F;
    contact.normal.z = 1;
    update(&prop);
    assert(prop.state == HIT_MOTION_PLAY && prop.scale_z == 1 && !prop.frame &&
           plays == 1 && moves == 1);
    update(&prop);
    assert(prop.state == HIT_MOTION_PLAY && prop.frame == 1.5F && moves == 2);
    update(&prop);
    assert(prop.state == HIT_MOTION_HOLD && prop.frame == 2 && moves == 3);
    sound.finished = 1;
    update(&prop);
    assert(prop.state == HIT_MOTION_HOLD && !prop.sound && stops == 1 &&
           prepared == 5);
    prop.state = HIT_MOTION_REMOVE;
    update(&prop);
    assert(removed == 1 && prepared == 5);
    contact.normal.x = 1;
#endif
    /* during attract playback, or without a sound ID, the prop starts with
     * no sound */
    prop.state = HIT_MOTION_IDLE;
    attract_playback = 1;
    update(&prop);
    assert(prop.state == HIT_MOTION_PLAY && !prop.sound && plays == 1);
#ifndef TEST_TURN
    assert(prop.scale_z == -1);
#endif
    prop.state = HIT_MOTION_IDLE;
    attract_playback = 0;
    prop.sound_id = -1;
    update(&prop);
    assert(prop.state == HIT_MOTION_PLAY && !prop.sound && plays == 1);
    return 0;
}
