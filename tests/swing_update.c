#include <assert.h>
#include "stages/kogane/impact.h"
#include "stages/shibuya/gate.h"
#include "stages/kogane/swing.h"

/* a held swing returns once its squared distance from the reference point
 * passes these. the first is the stage 1 swing's, the second the swing
 * prop's */
#define STAGE1_SWING_RETURN_DISTANCE_SQ 40000
#define SWING_PROP_RETURN_DISTANCE_SQ 4225

Vec3 stage1_swing_axis = {1, 0, 0};
Vec3 swing_prop_turn_axis = {1, 0, 0};
Vec3 stage1_gate_axis = {1, 0, 0};
int attract_playback;

static SoundEffect effect;
static Task *owner;
static Vec3 *position;
static int bank, starts, moves, stops, prepared, failed;
static float distance_sq;
static int matrix_step, transforms, probes;

static void setup(Task *task, Vec3 *source, int group)
{
    owner = task;
    position = source;
    bank = group;
    starts = moves = stops = prepared = failed = 0;
    matrix_step = transforms = probes = 0;
    attract_playback = effect.finished = 0;
}

int njPushMatrix(float (*matrix)[16])
{
    assert(!matrix && matrix_step == 0);
    matrix_step = 1;
    return 1;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(!matrix && matrix_step == 1);
    matrix_step = 2;
}

void rotate_y(int angle)
{
    assert(angle == 0x4000 && matrix_step == 2);
    matrix_step = 3;
}

void transform_vector(Vec3 *axis, Vec3 *out)
{
    assert(matrix_step == 3);
    assert(axis != &swing_prop_turn_axis && axis != &stage1_swing_axis);
    assert(axis->x == (bank == 17 ? -1 : 1) && axis->y == 0 && axis->z == 0);
    out->x = out->y = 0;
    out->z = -axis->x;
    matrix_step = 4;
}

int njPopMatrix(unsigned count)
{
    assert(count == 1 && matrix_step == 4);
    matrix_step = 0;
    ++transforms;
    return 1;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *source, int group,
                         int id, int channel)
{
    assert(!matrix_step && !attract_playback);
    assert(!type && parent == owner && source == position);
    assert(group == bank && id == 12 && channel == -1);
    ++starts;
    return failed ? 0 : &effect;
}

void position_effect(SoundEffect *sound, Vec3 *source)
{
    assert(sound == &effect && !sound->finished && source == position);
    ++moves;
}

void delete_task(Task *task)
{
    assert(task == &effect.task && effect.finished);
    ++stops;
}

float stage_reference_distance_sq(Vec3 *source)
{
    assert(source == position);
    ++probes;
    return distance_sq;
}

void prepare_stage1_swing(Stage1Swing *prop)
{
    assert(&prop->task == owner && !matrix_step);
    assert(!prop->sound || !prop->sound->finished);
    ++prepared;
}

void prepare_swing_prop(SwingProp *prop)
{
    assert(&prop->task == owner && !matrix_step);
    assert(!prop->sound || !prop->sound->finished);
    ++prepared;
}

static void test_track_selection(void)
{
    Stage1Swing p = {0};
    KeyMotion first = {0}, second = {0};
    PairHit pair = {0};
    Hit hit = {0};
    setup(&p.task, &p.position, 4);
    p.rotation.y = 0x4000;
    p.first = &first;
    p.second = &second;
    p.sound_id = 12;
    p.speed = 1.5F;
    p.frame = 9;
    update_stage1_swing(&p);
    assert(!p.state && p.frame == 9 && !transforms && !starts && prepared == 1);

    hit.data = &pair;
    p.hits = &hit;
    pair.other_direction.x = 2;
    second.frames = 4;
    update_stage1_swing(&p);
    assert(p.state == 1 && p.track == &second && !p.frame && transforms == 1);
    assert(p.sound == &effect && starts == 1 && moves == 1);
    update_stage1_swing(&p);
    update_stage1_swing(&p);
    assert(p.state == 1 && p.frame == 3 && moves == 3 && !probes);
    update_stage1_swing(&p);
    assert(p.state == 2 && p.frame == 3 && moves == 4 && !probes);
    distance_sq = STAGE1_SWING_RETURN_DISTANCE_SQ;
    effect.finished = 1;
    update_stage1_swing(&p);
    assert(p.state == 2 && !p.sound && stops == 1 && probes == 1);
    distance_sq = STAGE1_SWING_RETURN_DISTANCE_SQ + 1;
    update_stage1_swing(&p);
    assert(p.state == 3 && p.frame == 3 && probes == 2);
    update_stage1_swing(&p);
    assert(p.state == 3 && p.frame == 1.5F);
    update_stage1_swing(&p);
    assert(!p.state && !p.frame && transforms == 1 && prepared == 9);

    /* a cross product of 0 takes the first track */
    pair.other_direction.x = 0;
    /* attract playback starts no sound */
    attract_playback = 1;
    /* KeyMotion counts frames in 32 bits. a track of 65539 frames holds the
     * swing at frame 65538, not 2 */
    first.frames = 65539;
    update_stage1_swing(&p);
    assert(p.track == &first && p.state == 1 && starts == 1 && !p.sound);
    p.frame = 65536;
    update_stage1_swing(&p);
    assert(p.frame == 65537.5F && p.state == 1);
    update_stage1_swing(&p);
    assert(p.frame == 65538 && p.state == 2);
}

static void test_mirror_scale(void)
{
    SwingProp p = {0};
    Motion motion = {0};
    PairHit pair = {0};
    Hit hit = {0};
    setup(&p.task, &p.position, 16);
    p.rotation.y = 0x4000;
    p.motion = &motion;
    p.sound_id = 12;
    p.speed = 1.25F;
    p.hits = &hit;
    hit.data = &pair;
    pair.other_direction.x = 1;
    motion.frames = 3;
    update_swing_prop(&p);
    assert(p.state == 1 && p.scale == -1 && p.frame == 0);
    assert(starts == 1 && p.sound == &effect && moves == 1);
    update_swing_prop(&p);
    assert(p.state == 1 && p.frame == 1.25F);
    update_swing_prop(&p);
    assert(p.state == 2 && p.frame == 2 && p.scale == -1);
    distance_sq = SWING_PROP_RETURN_DISTANCE_SQ;
    update_swing_prop(&p);
    assert(p.state == 2 && probes == 1);
    distance_sq = SWING_PROP_RETURN_DISTANCE_SQ + 1;
    update_swing_prop(&p);
    assert(p.state == 3 && p.frame == 2 && probes == 2);
    update_swing_prop(&p);
    assert(p.state == 3 && p.frame == 0.75F && p.scale == -1);
    update_swing_prop(&p);
    assert(!p.state && !p.frame && p.scale == 1 && transforms == 1);

    /* the second hit starts no sound, since the first is still held.
     * update_prop_sound releases that finished sound later in the update */
    pair.other_direction.x = -1;
    effect.finished = 1;
    update_swing_prop(&p);
    assert(p.state == 1 && p.scale == 1 && transforms == 2 && prepared == 8);
    assert(!p.sound && starts == 1 && stops == 1 && moves == 7);
    /* Motion counts frames in an unsigned short. a count of 0x8002 holds the
     * swing at frame 32769. a signed count would hold it at once */
    motion.frames = 0x8002;
    p.frame = 32767;
    update_swing_prop(&p);
    assert(p.state == 1 && p.frame == 32768.25F);
    update_swing_prop(&p);
    assert(p.state == 2 && p.frame == 32769);

    p.state = 0;
    p.sound_id = -1;
    update_swing_prop(&p);
    assert(p.state == 1 && !p.sound && starts == 1);
    p.state = 0;
    p.sound_id = 12;
    failed = 1;
    update_swing_prop(&p);
    assert(p.state == 1 && !p.sound && starts == 2 && moves == 7);
}

void prepare_stage1_gate(Stage1Swing *prop)
{
    assert(&prop->task == owner && !matrix_step);
    ++prepared;
}

static void test_gate(void)
{
    Stage1Swing p = {0};
    KeyMotion first = {0}, second = {0};
    PairHit pair = {0};
    Hit hit = {0};
    setup(&p.task, &p.position, 16);
    p.rotation.y = 0x4000;
    p.first = &first;
    p.second = &second;
    p.sound_id = 12;
    p.speed = 2;
    p.hits = &hit;
    hit.data = &pair;
    pair.other_direction.x = -2;
    first.frames = 3;
    update_stage1_gate(&p);
    assert(p.state == 1 && p.track == &first && !p.frame && starts == 1);
    update_stage1_gate(&p);
    assert(p.state == 1 && p.frame == 2 && moves == 2);
    effect.finished = 1;
    update_stage1_gate(&p);
    assert(!p.state && !p.frame && !p.sound && stops == 1);
    assert(!probes && transforms == 1 && prepared == 3);
    pair.other_direction.x = 2;
    attract_playback = 1;
    update_stage1_gate(&p);
    assert(p.state == 1 && p.track == &second && !p.sound && starts == 1);
}

Vec3 impact_axis = {-1, 0, 0};
static Vec3 velocity;

Vec3 *get_stage_velocity(void)
{
    return &velocity;
}

float njCos(int angle)
{
    assert(angle == 0x1555);
    return 0.875F;
}

void prepare_impact_prop(ImpactProp *prop)
{
    assert(&prop->task == owner && !matrix_step);
    ++prepared;
}

static void test_impact(void)
{
    ImpactProp p = {0};
    Hit hit = {0};
    int i;
    setup(&p.task, &p.position, 17);
    p.rotation.y = 0x4000;
    p.hits = &hit;
    p.sound_id = 12;
    hit.id = 105;
    update_impact_prop(&p);
    assert(!transforms && !p.state);
    hit.id = 106;
    velocity.x = 0.875F;
    update_impact_prop(&p);
    assert(transforms == 1 && !p.state && !starts);
    velocity.x = 1;
    update_impact_prop(&p);
    assert(p.state == 1 && p.rotation_step.x == 1200 && p.sound == &effect &&
           starts == 1);
    for (i = 0; i < 10; ++i) {
        update_impact_prop(&p);
    }
    assert(p.state == 1 && p.ticks == 10 && p.rotation.x == 12000);
    update_impact_prop(&p);
    assert(p.state == 2 && p.ticks == 11 && p.rotation.x == 13200);
    effect.finished = 1;
    update_impact_prop(&p);
    assert(p.ticks == 11 && p.rotation.x == 13200 && stops == 1 && !p.sound);
    p.state = 0;
    attract_playback = 1;
    velocity.x = -1;
    update_impact_prop(&p);
    assert(p.state == 1 && p.rotation_step.x == -1200 && !p.ticks && !p.sound);
}

int main(void)
{
    test_impact();
    test_gate();
    test_track_selection();
    test_mirror_scale();
    return 0;
}
