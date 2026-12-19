/* Compare the bound rig with the full sparse-key walk at every half tick. */
#include <assert.h>
#include <string.h>
#include "stages/spawn_task.h"
#include "stages/models.h"

/* Keep the matrix calls observable on the host. */
#define DREAMCAST
#include "../engine/dc/traffic.c"

typedef struct {
    KeyMotion motion;
    RotationTrack track[JOINTS];
    VectorKey road[4];
    RotationKey heading[4], front[4], other[4], axle[4];
    Model nodes[JOINTS];
    Mesh parts[JOINTS];
    int data[2];
} Archive;

_Alignas(Archive) unsigned char stage_buffer[sizeof(Archive)];
Model *stage1_group6_models[CARS], *stage1_group6_alt_models[CARS];
KeyMotion *stage1_group6_motions[8];
KeyRenderer key_renderers[KEY_TRACK_COUNT] = {[KEY_ROTATION_TRACK] =
                                                  draw_key_rotations};
VectorSampler position_samplers[KEY_SAMPLER_COUNT] = {linear_position};
RotationSampler rotation_samplers[KEY_SAMPLER_COUNT] = {linear_rotation};
VectorSampler scale_samplers[KEY_SAMPLER_COUNT] = {linear_scale};

typedef struct {
    void *mesh;
    Vec3 position, scale;
    Angles rotation;
} Pose;

static Pose stack[3], drawn[JOINTS];
static unsigned depth, calls, parts;
static int stage, reject, separate_body;

void njMemCopy4(void *dst, const void *src, int count)
{
    memcpy(dst, src, count * 4);
}

void interpolate_vector(Vec3 *out, Vec3 *a, Vec3 *b, float t)
{
    *out = (Vec3){a->x + (b->x - a->x) * t, a->y + (b->y - a->y) * t,
                  a->z + (b->z - a->z) * t};
}

void begin_toon_draw(void)
{
    assert(!depth);
    calls = parts = 0;
}

void njSetkmPointer(void)
{
    assert(!depth && calls == JOINTS);
}

int njPushMatrixEx(void)
{
    assert(depth < 2);
    stack[depth + 1] = stack[depth];
    ++depth;
    return 1;
}

int njPopMatrixEx(void)
{
    assert(depth);
    --depth;
    return 1;
}

void njTranslateEx(Vec3 *p)
{
    stack[depth].position = *p;
}

void njRotateEx(Angles *r, int order)
{
    assert(!order);
    stack[depth].rotation = *r;
}

void njScaleEx(Vec3 *s)
{
    stack[depth].scale = *s;
}

void draw_toon_joint(void *mesh)
{
    assert(calls < JOINTS);
    drawn[calls] = stack[depth];
    drawn[calls++].mesh = mesh;
}

int shine_active_stage(void)
{
    return stage;
}

int traffic_part_match(const Mesh *mesh, const Mesh *first, int force_alpha)
{
    return !reject && !(separate_body && force_alpha);
}

int traffic_part_draw(Mesh *mesh, int reuse)
{
    /* The second part clips and breaks the run. */
    assert(reuse == (parts == 1));
    draw_toon_joint(mesh);
    return ++parts == 1;
}

static void compare(SpawnTask *spawn, int bound)
{
    Pose reference[JOINTS];
    float frame = spawn->frame;
    draw_key_motion(spawn->model, spawn->motion,
                    spawn->sample.half &&
                            spawn->sample.frame < spawn->motion->frames
                        ? spawn->sample.frame
                        : frame);
    memcpy(reference, drawn, sizeof drawn);
    draw_spawn_motion(spawn);
    assert(spawn->frame == frame);
    assert(parts == (bound ? WHEELS + !separate_body : 0));
    assert(!memcmp(reference, drawn, sizeof drawn));
}

int main(void)
{
    Archive *a = (Archive *)stage_buffer;
    *a = (Archive){.road = {{0, {1, 2, 3}},
                            {7, {-6, 3, 1}},
                            {18, {8, 2, 0}},
                            {1199, {1200, 0, 42}}},
                   .heading = {{0, {1, 2, -3}},
                               {8, {1, -225, -3}},
                               {15, {1, -865, -3}},
                               {1199, {1, 61123, -3}}},
                   .front = {{0, {2, 3, 0}},
                             {2, {-122, -4, 0}},
                             {17, {21, 556, 0}},
                             {1199, {123, 42, 0}}},
                   .axle = {{0, {6, 0, 0}},
                            {5, {300, 0, 0}},
                            {16, {-3302, 0, 0}},
                            {1199, {222, 0, 0}}}};
    memcpy(a->other, a->front, sizeof a->other);
    a->track[0] = (RotationTrack){a->road, a->heading, 4, 4};
    a->track[2] = (RotationTrack){NULL, a->front, 0, 4};
    a->track[3] = (RotationTrack){NULL, a->other, 0, 4};
    a->track[4] = (RotationTrack){NULL, a->axle, 0, 4};
    a->motion =
        (KeyMotion){a->track, 1200, CHANNEL_POSITION | CHANNEL_ROTATION, 2};
    for (unsigned i = 0; i < JOINTS; ++i) {
        a->nodes[i].flags = MODEL_UNIT_SCALE;
        a->nodes[i].mesh = a->parts + i;
        a->nodes[i].position = (Vec3){i, 2, 3};
        a->parts[i].vertices = a->data;
        a->parts[i].polygons = a->data;
        if (i && i + 1 < JOINTS) {
            a->nodes[i].sibling = a->nodes + i + 1;
        }
    }
    a->nodes[0].child = a->nodes + 1;
    a->nodes[1].flags |= MODEL_UNIT_POSITION | MODEL_UNIT_ROTATION;
    a->nodes[3].flags &= ~MODEL_UNIT_SCALE;
    a->nodes[3].scale = (Vec3){1.5F, -2, 0.125F};
    stage1_group6_models[1] = a->nodes;
    stage1_group6_alt_models[2] = a->nodes;
    stage1_group6_motions[7] = &a->motion;
    SpawnTask spawn = {.index = 1,
                       .model = a->nodes,
                       .near_model = a->nodes,
                       .motion = &a->motion};
    compare(&spawn, 0);
    bind_traffic();
    for (int i = 0; i < 2400; ++i) {
        spawn.frame = i * 0.5F;
        compare(&spawn, i < 2398);
    }
    /* The midpoint follows both the road and the steering keys. */
    for (int i = 1; i < 1200; ++i) {
        spawn.frame = i;
        spawn.sample.frame = i - 0.5F;
        spawn.sample.half = 1;
        compare(&spawn, 1);
        spawn.sample.half = 0;
        compare(&spawn, i < 1199);
    }
    spawn.frame = 14.25F;
    spawn.sample.half = 1;
    spawn.sample.frame = 1200;
    compare(&spawn, 0);
    spawn.sample.frame = 13.75F;
    /* A reload can reuse the motion address with a different key range. */
    ++a->motion.frames;
    compare(&spawn, 0);
    --a->motion.frames;
    spawn.index = 2;
    spawn.near_model = NULL;
    compare(&spawn, 1);
    spawn.index = -1;
    compare(&spawn, 0);
    spawn.index = 1;
    spawn.near_model = a->nodes;
    stage = -1;
    compare(&spawn, 0);
    stage = 0;
    spawn.pulse = PULSE_EXPAND;
    compare(&spawn, 0);
    spawn.pulse = PULSE_IDLE;
    reset_traffic();
    compare(&spawn, 0);

    /* Reload the same addresses with asymmetric steering or a new material. */
    ++a->other[1].value.x;
    bind_traffic();
    compare(&spawn, 0);
    --a->other[1].value.x;
    reject = 1;
    bind_traffic();
    compare(&spawn, 0);
    reject = 0;
    separate_body = 1;
    bind_traffic();
    compare(&spawn, 1);
    separate_body = 0;
    bind_traffic();
    compare(&spawn, 1);
    a->heading[2].frame = 8;
    bind_traffic();
    assert(!routes[1].motion);
    return 0;
}
