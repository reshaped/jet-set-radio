#include <assert.h>
#include "player/player.h"
#include "stages/benten/trigger.h"
#include "stages/bantam/gate.h"
#include "stages/bantam/swing.h"
#include "stages/bantam/overrides.h"
#include "stages/grind_square/animated.h"

void update_stage3_swing(TriggerProp *);
void update_stage5_gate(Task *);
void update_stage5_barrier(Task *);
void update_stage5_swing(Task *);

int attract_playback;
PaddedAxis stage5_gate_axis = {{0, 0, 1}, 0};
PaddedAxis stage5_barrier_axis = {{0, 0, 1}, 0};
PaddedAxis stage5_swing_update_axis = {{0, 0, 1}, 0};
Vec3 stage3_swing_axis = {0, 0, 1};
Vec3 stage6_prop_sound_position, stage6_prop_joint_position;
JointPoints *stage6_prop_joint;

static Player player;
static Vec3 reference, velocity;
static SoundEffect sound, effects[4];
static Motion motion;
static Task *owner;
static Vec3 *origin;
static float distance_sq, scale_z, visible_z;
static int depth, draws, bodies, groups, plays, stopped, removed;
static int moved[4], started[4], deleted[4];
static Stage6Animated animated;

static void reset(Task *task, Vec3 *position)
{
    assert(!depth);
    owner = task;
    owner->id = 1693;
    origin = position;
    player = (Player){0};
    player.task.id = 106;
    sound = (SoundEffect){0};
    motion.frames = 3;
    velocity.z = 1;
    draws = bodies = groups = plays = stopped = removed = 0;
    distance_sq = 0;
    attract_playback = 0;
}

Task *find_task(int id)
{
    return id == player.task.id ? &player.task : 0;
}
Vec3 *get_stage_reference(void)
{
    return &reference;
}
Vec3 *get_stage_velocity(void)
{
    return &velocity;
}
float stage_reference_distance_sq(Vec3 *p)
{
    assert(p == origin);
    return distance_sq;
}
int njPushMatrix(float (*m)[16])
{
    assert(!m && !depth);
    ++depth;
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    assert(!m && depth == 1);
}
void rotate_y(int angle)
{
    assert(!angle && depth == 1);
}
int njPopMatrix(unsigned n)
{
    assert(n == 1 && depth == 1);
    --depth;
    return 1;
}
int njPushMatrixEx(void)
{
    ++depth;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth > 0);
    --depth;
    return 1;
}
void njTranslateEx(Vec3 *p)
{
    assert(p == origin && depth == 1);
}
void njRotateEx(Angles *angles, int order)
{
    assert(angles && !order && depth == 1);
}
void njScaleEx(Vec3 *p)
{
    assert(depth > 0);
    scale_z = p->z;
}
void njGetMatrix(float matrix[4][4])
{
    assert(matrix == owner->matrix && (owner->flags & TASK_MATRIX));
    visible_z = scale_z;
}

void transform_vector(Vec3 *v, Vec3 *out)
{
    assert(depth == 1 && !v->x && !v->y && v->z == 1);
    *out = *v;
}

float vector_dot(Vec3 *a, Vec3 *b)
{
    assert(!depth);
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

void queue_prop_draw(Task *task, TextureList *textures, Model *model, Motion *m,
                     float frame)
{
    assert(task == owner && depth && m == &motion);
    assert(!textures && !model && frame >= 0 && frame < m->frames);
    ++draws;
}

void register_body_track(CollisionBody *body, KeyMotion *track, float frame,
                         Hit **hits, int id, Vec3 *points)
{
    assert(!body && !track && !frame && hits && id == owner->id && !points);
    assert(depth && (depth == 1 || scale_z > 0));
    ++bodies;
}

void register_collision_track(CollisionGroup *group, KeyMotion *track,
                              float frame, Hit **hits, int id, Vec3 *points)
{
    Stage5Gate *gate = (Stage5Gate *)owner;
    assert(!group && !track && !frame && id == owner->id && !points);
    assert(hits == (groups % 2 ? &gate->back_hits : &gate->front_hits));
    assert(depth == 2 && scale_z > 0);
    ++groups;
}

SoundEffect *play_effect(int type, Task *task, Vec3 *p, int bank, int id,
                         int channel)
{
    assert(!type && task == owner && p == origin && !attract_playback);
    assert(bank == 4 && id == 14 && channel == -1);
    ++plays;
    return &sound;
}

SoundEffect *play_stage5_effect(Task *task, unsigned id, Vec3 *p)
{
    assert(task == owner && id == 23 && p == origin && !attract_playback);
    ++plays;
    return &sound;
}

void delete_task(Task *task)
{
    int i;
    if (task == owner) {
        ++removed;
    } else if (task == &sound.task) {
        ++stopped;
    } else {
        for (i = 0; i < 4; ++i) {
            if (task == &effects[i].task) {
                break;
            }
        }
        assert(i < 4);
        ++deleted[i];
        ++stopped;
    }
}

static void test_trigger(void)
{
    TriggerProp prop = {0};
    Hit hit = {0};
    reset(&prop.task, &prop.position);
    prop.motion = &motion;
    prop.scale.z = 3;
    prop.sound = 14;
    update_stage3_swing(&prop);
    assert(prop.state == 1 && draws == 1 && bodies == 1);
    prop.hits = &hit;
    update_stage3_swing(&prop);
    assert(prop.state == 2 && visible_z == -3 && scale_z == 3 && plays == 1);
    update_stage3_swing(&prop);
    update_stage3_swing(&prop);
    assert(prop.state == 3 && prop.frame == 2);
    player.position.x = 100;
    update_stage3_swing(&prop);
    assert(prop.state == 3);
    player.position.y = 1;
    update_stage3_swing(&prop);
    assert(prop.state == 4);
    update_stage3_swing(&prop);
    update_stage3_swing(&prop);
    assert(prop.state == 1 && !prop.frame);
    distance_sq = 80000;
    attract_playback = 1;
    velocity.z = -1;
    update_stage3_swing(&prop);
    assert(visible_z == 3 && draws == 8 && bodies == 8 && plays == 1);
    prop.state = 5;
    update_stage3_swing(&prop);
    assert(removed == 1);
}

static void test_gate(void)
{
    Stage5Gate prop = {0};
    PairHit pair = {0};
    Hit hit = {0};
    reset(&prop.task, &prop.position);
    prop.motion = &motion;
    prop.scale.z = -4;
    prop.sound = 23;
    distance_sq = 10000;
    update_stage5_gate(&prop.task);
    assert(prop.state == 1 && !draws && bodies == 1 && groups == 2);
    prop.hits = &hit;
    hit.type = 4;
    hit.data = &pair;
    pair.other_direction.z = 1;
    update_stage5_gate(&prop.task);
    assert(prop.state == 2 && plays == 1 && prop.effect == &sound &&
           visible_z == 4);
    update_stage5_gate(&prop.task);
    update_stage5_gate(&prop.task);
    player.position.z = 101;
    update_stage5_gate(&prop.task);
    assert(prop.state == 4 && prop.frame == 2);
    update_stage5_gate(&prop.task);
    update_stage5_gate(&prop.task);
    assert(prop.state == 1 && !prop.frame);
    prop.hits = 0;
    prop.front_hits = &hit;
    sound.finished = 1;
    update_stage5_gate(&prop.task);
    assert(visible_z == -4 && scale_z == 4 && plays == 1 && stopped == 1 &&
           !prop.effect);
    prop.state = 1;
    prop.front_hits = 0;
    prop.back_hits = &hit;
    distance_sq = 40000;
    attract_playback = 1;
    update_stage5_gate(&prop.task);
    assert(visible_z == 4 && plays == 1 && bodies == 8 && groups == 16);
}

static void test_barrier(void)
{
    Stage5Barrier prop = {0};
    Hit hit = {0};
    reset(&prop.task, &prop.position);
    prop.motion = &motion;
    prop.scale.z = 2;
    prop.sound = 23;
    player.task.id = 107;
    player.velocity.z = -1;
    player.position.z = 50;
    distance_sq = 40000;
    update_stage5_barrier(&prop.task);
    assert(prop.state == 1 && !draws && !bodies);
    player.position.z = 49;
    prop.hits = &hit;
    hit.id = 107;
    update_stage5_barrier(&prop.task);
    assert(visible_z == -2 && prop.state == 2 && bodies == 1 && !draws &&
           plays == 1);
    update_stage5_barrier(&prop.task);
    assert(prop.frame == 0.5F);
    prop.frame = 1.5F;
    update_stage5_barrier(&prop.task);
    assert(prop.frame == 2 && prop.state == 3);
    update_stage5_barrier(&prop.task);
    assert(removed == 1);
    prop.state = 1;
    hit.id = 106;
    attract_playback = 1;
    update_stage5_barrier(&prop.task);
    assert(visible_z == 2 && plays == 1);
}

static void test_swing(void)
{
    Stage5Swing prop = {0};
    Hit hit = {0};
    reset(&prop.task, &prop.position);
    prop.motion = &motion;
    prop.scale.z = 2;
    prop.sound = 23;
    prop.hits = &hit;
    update_stage5_swing(&prop.task);
    update_stage5_swing(&prop.task);
    assert(prop.state == 1 && !plays);
    hit.id = 106;
    update_stage5_swing(&prop.task);
    assert(prop.state == 2 && plays == 1 && visible_z == -2);
    update_stage5_swing(&prop.task);
    update_stage5_swing(&prop.task);
    assert(prop.state == 3 && prop.frame == 2 && draws == 5 && bodies == 5);
    distance_sq = 2500;
    update_stage5_swing(&prop.task);
    assert(prop.color.alpha == -1.0F / 30.0F && bodies == 5 && draws == 5);
    prop.color.alpha = -0.99F;
    update_stage5_swing(&prop.task);
    assert(prop.state == 4 && prop.color.alpha == -1);
    update_stage5_swing(&prop.task);
    assert(removed == 1);
}

int motion_points(Model *model, Motion *m, float frame, JointPoints **targets)
{
    assert(!model && m == &motion && frame == animated.frame &&
           targets == &stage6_prop_joint);
    stage6_prop_joint_position = (Vec3){1, 2, 3};
    return 1;
}

void register_collision_motion(CollisionGroup *group, Motion *m, float frame,
                               Hit **hits, int id, Vec3 *points)
{
    assert(!group && m == &motion && frame == animated.frame &&
           hits == &animated.hits);
    assert(id == owner->id && !points && depth == 1 && groups == bodies);
    ++groups;
}

void register_body_motion(CollisionBody *body, Motion *m, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(!body && m == &motion && frame == animated.frame &&
           hits == &animated.body_hits);
    assert(id == owner->id && !points && depth == 1 && groups == bodies + 1);
    ++bodies;
}

SoundEffect *play_stage6_effect(Task *task, unsigned id, Vec3 *position)
{
    unsigned slot = id - 0x10002d;
    assert(slot < 4 && task == owner &&
           position == &stage6_prop_sound_position);
    assert(!animated.sounds[slot]);
    ++started[slot];
    effects[slot].finished = 0;
    return &effects[slot];
}

void position_stage6_effect(SoundEffect *effect, Vec3 *position)
{
    int i;
    for (i = 0; i < 4; ++i) {
        if (effect == &effects[i]) {
            break;
        }
    }
    assert(i < 4 && position == &stage6_prop_sound_position);
    assert(position->x == 11 && position->y == 22 && position->z == 33);
    ++moved[i];
}

static void test_animated(void)
{
    Stage6Animated *prop = &animated;
    Hit hit = {0};
    reset(&prop->task, &prop->position);
    motion.frames = 203;
    prop->motion = &motion;
    prop->position = (Vec3){10, 20, 30};
    reference = prop->position;
    update_stage6_animated(prop);
    assert(prop->state == 1 && prop->frame == 27 && groups == 1 &&
           bodies == 1 && draws == 1);
    distance_sq = 250000;
    reference.y = 50;
    update_stage6_animated(prop);
    assert(prop->state == 1 && groups == 1 && bodies == 1 && draws == 1);
    reference.y = 49;
    update_stage6_animated(prop);
    assert(prop->state == 2 && started[0] == 1 && moved[0] == 1);
    prop->frame = 1;
    update_stage6_animated(prop);
    assert(!prop->frame && prop->state == 2);
    update_stage6_animated(prop);
    assert(!prop->frame && prop->state == 3 && !prop->sounds[0] &&
           stopped == 1 && deleted[0] == 1);
    reference.x += 151;
    update_stage6_animated(prop);
    assert(prop->state == 4 && started[0] == 2);
    prop->frame = 27;
    update_stage6_animated(prop);
    assert(prop->state == 1 && prop->frame == 27 && !prop->sounds[0] &&
           stopped == 2 && deleted[0] == 2);
    assert(started[1] == 1 && moved[1] == 1);
    effects[1].finished = 1;
    prop->body_hits = &hit;
    hit.id = 106;
    update_stage6_animated(prop);
    assert(prop->state == 5 && !prop->sounds[1] && stopped == 3 &&
           deleted[1] == 1 && moved[1] == 2);
    assert(started[2] == 1 && moved[2] == 1);
    prop->frame = 200;
    update_stage6_animated(prop);
    assert(prop->frame == 201 && started[3] == 1 && moved[3] == 1);
    effects[3].finished = 1;
    update_stage6_animated(prop);
    assert(prop->frame == 202 && prop->state == 5 && !prop->sounds[3] &&
           stopped == 4 && deleted[3] == 1);
    update_stage6_animated(prop);
    assert(prop->frame == 202 && prop->state == 6);
    update_stage6_animated(prop);
    assert(prop->state == 7 && started[2] == 1);
    prop->frame = 29;
    update_stage6_animated(prop);
    assert(prop->frame == 27 && prop->state == 7);
    update_stage6_animated(prop);
    assert(prop->frame == 27 && prop->state == 1 && started[3] == 2);
    prop->state = 8;
    update_stage6_animated(prop);
    assert(removed == 1 && groups == 1 && bodies == 1 && draws == 1);
}

int main(void)
{
    test_trigger();
    test_gate();
    test_barrier();
    test_swing();
    test_animated();
    assert(!depth);
    return 0;
}
