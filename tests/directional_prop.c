#include <assert.h>

/* the build names one of the three directional updates in PROP_SOURCE. the
 * test takes PROP, TWO_WAY and DirectionalProp from that update */
#include PROP_SOURCE

int attract_playback;

static DirectionalProp prop;
static Vec3 velocity;
static Hit hit;
static Motion motion;
static SoundEffect sound;
static int step, transforms, prepared, plays, moves, stops;

Vec3 *get_stage_velocity(void)
{
    assert(step == 0);
    step = 1;
    return &velocity;
}

int njPushMatrix(float (*matrix)[16])
{
    assert(step == 1 && !matrix);
    step = 2;
    return 1;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(step == 2 && !matrix);
    step = 3;
}

void rotate_y(int angle)
{
    assert(step == 3 && angle == prop.rotation.y);
    step = 4;
}

void transform_vector(Vec3 *axis, Vec3 *direction)
{
    assert(step == 4 && axis != &PROP_AXIS);
    assert(axis->x == -1 && axis->y == 0 && axis->z == 0);
    direction->x = 0.6F;
    direction->y = 0;
    direction->z = 0.8F;
    step = 5;
}

int njPopMatrix(unsigned count)
{
    assert(step == 5 && count == 1);
    ++transforms;
    step = 0;
    return 1;
}

void PROP(prepare)(DirectionalProp *p)
{
    assert(!step && p == &prop);
    ++prepared;
}

SoundEffect *play_effect(int type, Task *task, Vec3 *position, int bank, int id,
                         int channel)
{
    assert(!step && prop.state == 1 && !prop.frame && !attract_playback);
    assert(task == &prop.task && position == &prop.position);
    assert(!type && bank == (TWO_WAY ? 25 : 16) && id == 31 && channel == -1);
    ++plays;
    return &sound;
}

void position_effect(SoundEffect *effect, Vec3 *position)
{
    assert(effect == &sound && !effect->finished && position == &prop.position);
    ++moves;
}

void delete_task(Task *task)
{
    assert(task == &sound.task && sound.finished);
    ++stops;
}

static void check_direction(float x, float z, int positive)
{
    int active = positive || TWO_WAY;
    prop = (DirectionalProp){0};
    prop.rotation.y = 123;
    prop.hits = &hit;
    prop.scale.x = prop.scale.y = prop.scale.z = 1;
    prop.motion = &motion;
    prop.frame = 7;
    prop.sound_id = 31;
#if TWO_WAY
    prop.sound_bank = 25;
#endif
    velocity.x = x;
    velocity.z = z;
    motion.frames = 2;
    sound.finished = 0;
    transforms = prepared = plays = moves = stops = 0;
    attract_playback = 0;
    hit.id = 105;
    PROP(update)(&prop);
    assert(prepared == 1 && !transforms && !plays && !prop.state);
    hit.id = TASK_PLAYER;
    PROP(update)(&prop);
    assert(prepared == 2 && transforms == 1 && !step);
    assert(prop.scale.x == 1 && prop.scale.y == 1);
    assert(prop.scale.z == (TWO_WAY && !positive ? -1 : 1));
    assert(prop.state == active && plays == active && moves == active);
    if (!active) {
        assert(!prop.sound && prop.frame == 7);
        return;
    }
    assert(prop.sound == &sound && prop.frame == 0);
    PROP(update)(&prop);
    assert(prop.state == 1 && prop.frame == 1 && moves == 2);
    sound.finished = 1;
    PROP(update)(&prop);
    assert(!prop.state && !prop.frame && transforms == 1 && prepared == 4);
    assert(!prop.sound && moves == 2 && stops == 1);
    attract_playback = 1;
    velocity.x = 0;
    velocity.z = 1;
    PROP(update)(&prop);
    assert(prop.state == 1 && prop.scale.z == 1 && transforms == 2);
    assert(!prop.sound && plays == 1 && moves == 2);
}

int main(void)
{
    check_direction(1, 2, 1);
    check_direction(2, 1, 0);
    /* this velocity runs along the turned axis, so the cross product is 0 */
    check_direction(0.6F, 0.8F, 0);
    return 0;
}
