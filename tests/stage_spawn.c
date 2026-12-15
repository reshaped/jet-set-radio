#include <assert.h>
#include <string.h>
#include "stages/spawn_task.h"
#include "stages/stage_targets.h"

/* prepare_stage_spawn tests these squared distances with <, so a spawn
 * exactly that far is out of range */
#define GROUP_DISTANCE_SQ 12100
#define NEAR_DISTANCE_SQ 90000

int attract_playback;
Vec3 stage_spawn_probe = {0, 0, 10};

static SpawnTask child;
static StageSpawn event;
static KeyMotion motion;
static CollisionBody body;
static CollisionGroup group;
static FollowVolume volume;
static Model near_model, far_model, left, right;
static SoundEffect sound;
static Vec3 reference;
static float distance, camera_distance;
static int matrices, poses, turns, angles, plays, moves, stops, deletes;
static int bodies, groups, volumes, targets, commands;

static void reset(void)
{
    memset(&child, 0, sizeof(child));
    event.child = &child.task;
    event.register_contact = 0;
    child.spawn = &event;
    child.task.id = 1183;
    child.motion = &motion;
    motion.frames = 5;
    child.near_model = &near_model;
    child.far_model = &far_model;
    distance = GROUP_DISTANCE_SQ;
    camera_distance = NEAR_DISTANCE_SQ;
    attract_playback = 1;
    bodies = groups = volumes = targets = commands = 0;
    poses = turns = angles = plays = moves = stops = deletes = 0;
}

void njSetCnkCurrentMotion(KeyMotion *track, float frame)
{
    assert(track == &motion && frame == child.frame);
    ++poses;
}

void njGetCnkMotionTranslate(Vec3 *v, int spline)
{
    assert(!spline);
    *v = (Vec3){5, 6, 7};
}

void njGetCnkMotionRotate(Angles *a, int spline)
{
    assert(!spline);
    *a = (Angles){10, 250, 30};
    ++turns;
}

float stage_reference_distance_sq(Vec3 *v)
{
    assert(v == &child.position);
    return distance;
}
float camera_distance_squared(Vec3 *v)
{
    assert(!matrices && v == &child.position);
    return camera_distance;
}

int njPushMatrixEx(void)
{
    assert(!matrices);
    ++matrices;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(matrices == 1);
    --matrices;
    return 1;
}
void njGetMatrix(float m[4][4])
{
    assert(matrices && (child.task.flags & TASK_MATRIX) &&
           m == child.task.matrix);
}
void njTranslateEx(Vec3 *v)
{
    assert(matrices && v == &child.position);
}
void njRotateEx(Angles *a, int order)
{
    assert(matrices && a == &child.rotation && !order);
}
void add_target_contact(Vec3 *v)
{
    assert(matrices && v == &child.position);
    ++targets;
}
void update_follow_volume(FollowVolume *v, int *hit)
{
    assert(matrices && v == &volume && !hit);
    ++volumes;
}

void register_body_track(CollisionBody *b, KeyMotion *m, float frame,
                         Hit **hits, int id, Vec3 *points)
{
    assert(matrices && b == &body && m == &motion && frame == child.frame);
    assert(hits == &child.hits && id == 1183 && !points);
    ++bodies;
}

void register_collision_track(CollisionGroup *g, KeyMotion *m, float frame,
                              Hit **hits, int id, Vec3 *points)
{
    assert(matrices && g == &group && m == &motion && frame == child.frame);
    assert(hits == &child.hits && id == 1183 && !points);
    ++groups;
}

void draw_spawn_command(SpawnCommand *c)
{
    (void)c;
}
void init_spawn_command(SpawnTask *t, SpawnCommand *c)
{
    (void)t;
    (void)c;
}
void destroy_spawn_command(SpawnCommand *c)
{
    (void)c;
}

Command *create_command(Task *task, CommandCallback draw, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    assert(!matrices && task == &child.task && size == sizeof(SpawnCommand));
    assert(draw == (CommandCallback)draw_spawn_command &&
           init == (CommandInit)init_spawn_command);
    assert(destroy == (CommandCallback)destroy_spawn_command);
    ++commands;
    return 0;
}

int njPushMatrix(float (*m)[16])
{
    assert(!m);
    njPushMatrixEx();
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    assert(matrices && !m);
}
int njPopMatrix(unsigned n)
{
    assert(n == 1);
    njPopMatrixEx();
    return 1;
}
void rotate_y(int angle)
{
    assert(matrices && angle == (angles % 2 ? -201 : 350));
    ++angles;
}

void transform_point(Vec3 *point, Vec3 *result)
{
    assert(matrices && point->x == 0 && point->y == 0 && point->z == 10);
    *result = (Vec3){angles % 2 ? 1 : -1, 0, 1};
}

Vec3 *get_stage_reference(void)
{
    assert(!attract_playback);
    return &reference;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *p, int bank, int id,
                         int channel)
{
    assert(!matrices && !type && parent == &child.task && p == &child.position);
    assert(bank == 17 && id == 23 && channel == -1);
    ++plays;
    return &sound;
}

void position_effect(SoundEffect *s, Vec3 *v)
{
    assert(s == &sound && v == &child.position);
    ++moves;
}

void delete_task(Task *task)
{
    if (task == &sound.task) {
        ++stops;
    } else {
        assert(!event.child && task == &child.task);
        ++deletes;
    }
}

static void test_ranges(void)
{
    reset();
    child.body = &body;
    child.group = &group;
    child.volume = &volume;
    event.register_contact = 1;
    update_stage_spawn(&child);
    assert(poses == 1 && !turns && child.position.y == 6);
    assert(bodies == 1 && !groups && !volumes && targets == 1);
    assert(child.model == &far_model && !commands);
    distance = PROP_DRAW_DISTANCE_SQ;
    camera_distance = NEAR_DISTANCE_SQ - 1;
    prepare_stage_spawn(&child);
    assert(bodies == 2 && groups == 1 && volumes == 1 && targets == 2);
    assert(child.model == &near_model && !commands);
    distance = PROP_DRAW_DISTANCE_SQ - 1;
    prepare_stage_spawn(&child);
    assert(commands == 1 && groups == 2 && volumes == 2 && !matrices);
}

static void test_modes(void)
{
    int mode;
    /* past the last frame, SPAWN_LOOP leaves the spawn in SPAWN_PLAY.
     * SPAWN_HOLD moves it to SPAWN_STOP, and SPAWN_ONCE to SPAWN_REMOVE. each
     * trigger mode ends its clip as mode % 3 does */
    for (mode = SPAWN_LOOP; mode <= SPAWN_TRIGGER_ONCE; ++mode) {
        reset();
        child.state = SPAWN_PLAY;
        child.mode = mode;
        child.frame = 3.75F;
        child.speed = 0.25F;
        update_stage_spawn(&child);
        assert(child.state == SPAWN_PLAY && child.frame == 4 &&
               child.rotation.y == 250);
        update_stage_spawn(&child);
        assert(poses == 2 && turns == 2 &&
               child.state == SPAWN_PLAY + mode % 3);
        assert(child.frame == (mode % 3 ? 4 : 0));
        if (child.state != SPAWN_PLAY) {
            child.task.flags = 0;
            update_stage_spawn(&child);
            assert(poses == 2 && turns == 2);
            if (mode % 3 == SPAWN_HOLD) {
                assert(!deletes && (child.task.flags & TASK_MATRIX));
            } else {
                assert(deletes == 1 && !event.child && !child.task.flags);
            }
        }
    }
}

static void test_sound_and_pulse(void)
{
    reset();
    child.state = SPAWN_PLAY;
    child.has_pair = 1;
    child.left = &left;
    child.right = &right;
    left.scale = right.scale = (Vec3){3, 3, 3};
    child.sound_id = 23;
    child.sound_angle = 201;
    child.sound_range_squared = 100;
    reference = (Vec3){5, 6, 17};
    update_stage_spawn(&child);
    assert(!child.armed && !plays);
    attract_playback = 0;
    update_stage_spawn(&child);
    assert(child.armed && !angles && !plays);
    /* the spawn plays its sound when the reference lies between two rays from
     * it. the transform_point stub aims the rays along x = z and x = -z. a
     * reference on a ray is outside, and one straight along +z is inside */
    reference = (Vec3){6, 6, 8};
    update_stage_spawn(&child);
    assert(child.armed && angles == 2 && !plays);
    reference.x = 5;
    update_stage_spawn(&child);
    assert(!child.armed && angles == 4 && plays == 1 && moves == 1);
    assert(child.sound == &sound && child.pulse == 2 && left.scale.y == 3 &&
           right.scale.z == 3);
    update_stage_spawn(&child);
    assert(plays == 1 && moves == 2 && left.scale.x == 2.75F &&
           right.scale.y == 2.75F);
    sound.finished = 1;
    left.scale = right.scale = (Vec3){1, 1, 1};
    update_stage_spawn(&child);
    assert(stops == 1 && !child.sound && !child.pulse && left.scale.z == 1 &&
           right.scale.x == 1);
    update_stage_spawn(&child);
    assert(plays == 1 && !child.armed && !matrices);
}

int main(void)
{
    test_ranges();
    test_modes();
    test_sound_and_pulse();
    return 0;
}
