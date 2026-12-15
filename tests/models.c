#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "collision/keyframes.h"

int motion_formats[32] = {
    [CHANNEL_POSITION | CHANNEL_ROTATION] = MOTION_ANGLES,
    [CHANNEL_POSITION | CHANNEL_SCALE | CHANNEL_SHORT_ANGLES] = MOTION_SHORT};
static Vec3 offsets[8];
static float scales[8] = {1}, radii[8] = {1};
static int last_rotation;
static int level, allocations, fail_allocation;

void *syMalloc(unsigned size)
{
    if (fail_allocation) {
        return NULL;
    }
    ++allocations;
    return calloc(1, size);
}

void syFree(void *ptr)
{
    --allocations;
    free(ptr);
}

int njPushMatrixEx(void)
{
    offsets[level + 1] = offsets[level];
    scales[level + 1] = scales[level];
    radii[level + 1] = radii[level];
    ++level;
    return 1;
}

int njPopMatrixEx(void)
{
    assert(level > 0);
    --level;
    return 1;
}
void njRotateEx(Angles *v, int order)
{
    assert(!order);
    last_rotation = v->z;
}
void njScaleEx(Vec3 *v)
{
    assert(v->x == 1 && v->z == 1);
    scales[level] *= v->y;
}

void njAddVector(Vec3 *dst, Vec3 *v)
{
    dst->x += v->x;
    dst->y += v->y;
    dst->z += v->z;
}

void njTranslateEx(Vec3 *v)
{
    njAddVector(&offsets[level], v);
}

float vector_distance(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return sqrtf(x * x + y * y + z * z);
}

void transform_point(Vec3 *src, Vec3 *dst)
{
    *dst = *src;
    dst->y *= scales[level];
    njAddVector(dst, &offsets[level]);
}

void transform_points(Vec3 *src, Vec3 *dst, unsigned count)
{
    while (count--) {
        transform_point(src++, dst++);
    }
}

#ifdef NONMATCHING
void njGetMatrix(NinjaMatrix *matrix)
{
    (*matrix)[15] = radii[level];
}
void njSetMatrix(NinjaMatrix *dst, NinjaMatrix *src)
{
    assert(!dst);
    radii[level] = (*src)[15];
}
#else
void njGetMatrix(float matrix[4][4])
{
    matrix[3][3] = radii[level];
}
void njSetMatrix(float dst[4][4], float src[4][4])
{
    assert(!dst);
    radii[level] = src[3][3];
}
#endif
void njCalcPoint(float matrix[4][4], Vec3 *src, Vec3 *dst)
{
    assert(!matrix);
    transform_point(src, dst);
}

void njCalcPoints(void *matrix, Vec3 *src, Vec3 *dst, int count)
{
    assert(!matrix);
    transform_points(src, dst, count);
}

void njMemCopy(void *to, const void *from, int size)
{
    memcpy(to, from, size);
}
void njMemCopy4(void *to, const void *from, int count)
{
    memcpy(to, from, count * 4);
}
float njFraction(float n)
{
    return n - floorf(n);
}

void interpolate_vector(Vec3 *out, Vec3 *a, Vec3 *b, float weight)
{
    out->x = a->x + weight * (b->x - a->x);
    out->y = a->y + weight * (b->y - a->y);
    out->z = a->z + weight * (b->z - a->z);
}

void interpolate_short_angles(Angles *out, ShortAngles *a, ShortAngles *b,
                              float weight)
{
    out->x = a->x + (int)(weight * (short)(b->x - a->x));
    out->y = a->y + (int)(weight * (short)(b->y - a->y));
    out->z = a->z + (int)(weight * (short)(b->z - a->z));
}

static void test_moving_faces(void)
{
    Vec3 vertices[] = {{1, 0, 4}, {4, -2, 5}, {2, 3, -1}, {99, 99, 99}};
    short order[] = {1, 0, 2};
    Face face = {.indices = order, .flags = 0x10001, .mask = 3, .tag = 12};
    Geometry shape = {vertices, &face, 4, 1};
    Attachment marker = {{0, 3, 0}, 1};
    Attachments list = {&marker, 1};
    CollisionModel leaf = {.type = COLLISION_MESH,
                           .mask = 3,
                           .shape = &shape,
                           .attachments = &list,
                           .position = {5, 0, 0},
                           .scale = {1, 1, 1}};
    CollisionModel root = {
        .mask = 7, .scale = {1, 1, 1}, .position = {1, 0, 0}, .child = &leaf};
    Vec3 points[2] = {{0}};
    Vec3 position[] = {{2, 0, 0}, {10, 0, 0}};
    Angles rotation[] = {{0, 0, -8}, {0, 0, 8}};
    MotionTrack tracks[] = {{CHANNEL_POSITION, position, NULL, NULL},
                            {CHANNEL_ROTATION, NULL, rotation, NULL}};
    Motion motion = {3, 2, tracks};
    VectorKey keys[] = {{0, {0, 0, 0}}, {2, {4, 0, 0}}, {6, {20, 0, 0}}};
    RotationKey angles[] = {{0, {0, 0, 0}}, {6, {0, 0, 24}}};
    PositionTrack positions[] = {{keys, 3}, {NULL, 0}};
    RotationTrack both[] = {{NULL, NULL, 0, 0}, {keys, angles, 3, 2}};
    KeyMotion track = {positions, 7, CHANNEL_POSITION, 0};
    Hit old, *hits = &old;
    CollisionGroup *g = create_collision_group(&root);
    MovingGeometry *mesh = g->parts[1].geometry;
    assert(g->mask == 7 && g->count == 2 && !g->parts[0].geometry);
    assert(!level && !mesh->current_vertex_buffer && mesh->faces != &face &&
           mesh->faces->tag == 12);
    assert(mesh->vertices[0][0].x == 7 && mesh->vertices[1][0].x == 7);
    assert(g->bounds.min.x == 0 && g->bounds.max.x == 10);
    assert(mesh->faces->bounds.min.x == 7 && mesh->faces->bounds.max.x == 10);
    assert(g->bounds.min.y == -2 && g->bounds.max.z == 5);

    leaf.position.x = 9;
    register_collision_motion(g, NULL, 0, &hits, 42, points);
    assert(!hits && group_entries[0][0].shape == g &&
           group_entries[0][0].id == 42);
    assert(mesh->current_vertex_buffer && mesh->vertices[0][0].x == 7 &&
           mesh->vertices[1][0].x == 11);
    assert(mesh->faces->bounds.min.x == 11 && g->bounds.max.x == 14);
    assert(points[1].x == 10 && points[1].y == 3 && points[0].x == 0);
    update_collision_motion(g, &motion, 1.25F, points);
    assert(last_rotation == 4 && !mesh->current_vertex_buffer && !level);
    assert(g->bounds.min.x == 8 && g->bounds.max.x == 21);
    assert(mesh->vertices[0][0].x == 18 && mesh->vertices[1][0].x == 11);
    assert(points[1].x == 17);
    register_collision_track(g, &track, 2.25F, NULL, 43, points);
    /* a KeyMotion's walk skips the root, which has no shape. a Motion's walk
     * starts the bounds at the root's origin, but this one starts them at the
     * leaf. the root's key still moves the leaf */
    assert(points[1].x == 14 && g->bounds.min.x == 14 && g->bounds.max.x == 18);
    assert(mesh->current_vertex_buffer && !level);
    track.tracks = both;
    track.channels |= CHANNEL_ROTATION;
    assert(transform_collision_track(g, &track, 6.25F));
    assert(points[1].x == 16 && last_rotation == 18 && !level);
    assert(!mesh->current_vertex_buffer && mesh->vertices[0][0].x == 17);
    assert(transform_collision_track(g, &track, 2));
    assert(points[1].x == 5 && last_rotation == 8);
    register_group(g, NULL, 44);
    assert(group_count == 3 && !level);
#ifdef NONMATCHING
    assert(transform_collision_motion(g, &motion, 3.25F));
    assert(points[1].x == 17 && last_rotation == 4);
    assert(transform_collision_track(g, &track, 9));
    assert(points[1].x == 5 && last_rotation == 8);
    hits = &old;
    track.channels = KEY_CHANNEL_COUNT;
    register_collision_track(g, &track, 0, &hits, 45, points);
    assert(!hits && group_count == 3);
    motion.index = 32;
    register_collision_motion(g, &motion, 0, &hits, 45, points);
    assert(!hits && group_count == 3);
#endif
    clear_group();
    free_collision_group(g);
}

static void test_body_parts(void)
{
    BoundingSphere sphere = {{0, 0, 0}, 2};
    CapsuleBounds tube = {{0, 0, 0}, {0, 4, 0}, 1};
    Vec3 corners[8];
    CollisionModel box = {
        .type = SHAPE_BOX, .mask = 3, .shape = corners, .scale = {1, 1, 1}};
    CollisionModel capsule = {.type = SHAPE_CAPSULE,
                              .mask = 2,
                              .shape = &tube,
                              .scale = {1, 1, 1},
                              .sibling = &box};
    CollisionModel root = {.type = SHAPE_SPHERE,
                           .mask = 1,
                           .shape = &sphere,
                           .position = {3, 0, 0},
                           .scale = {1, 1, 1},
                           .child = &capsule};
    CollisionBody *body;
    Vec3 scales[] = {{1, 1, 1}, {1, 3, 1}};
    ShortAngles rotation[] = {{0, 0, -2}, {0, 0, 12}};
    MotionTrack tracks[] = {{CHANNEL_SCALE, NULL, NULL, scales},
                            {CHANNEL_SCALE, NULL, NULL, scales},
                            {CHANNEL_SHORT_ANGLES, NULL, rotation, NULL}};
    Motion motion = {21, 2, tracks};
    VectorKey keys[] = {{0, {2, 0, 0}}, {5, {12, 0, 0}}};
    VectorKey size[] = {{0, {1, 1, 1}}, {5, {1, 5, 1}}};
    RotationKey turns[] = {{0, {0, 0, 0}}, {5, {0, 0, 80}}};
    ScaleTrack full[] = {
        {keys, NULL, size, 2, 0, 2}, {0}, {NULL, turns, NULL, 0, 2, 0}};
    KeyMotion track = {full, 6,
                       CHANNEL_POSITION | CHANNEL_ROTATION | CHANNEL_SCALE, 0};
    int i;
    for (i = 0; i < 8; ++i) {
        corners[i] = (Vec3){i & 1 ? 1 : -1, i & 2 ? 2 : -2, i & 4 ? 2 : -2};
    }
    body = create_body(1, 2, 3, &root);
    assert(body->mask == 1 && body->accepts == 2 && body->tag == 3 &&
           body->count == 3);
    assert(body->parts[0].previous.x == 3 && body->parts[0].position.x == 3);
    assert(body->parts[1].bounds.center.y == 2 &&
           body->parts[1].bounds.radius == 3);
    assert(body->parts[2].bounds.center.x == 3 &&
           body->parts[2].bounds.radius == 3);
    assert(body->parts[2].part == 3 && !level);

    root.position.x = 6;
    register_body_motion(body, NULL, 0, NULL, 1, NULL);
    assert(body->parts[1].previous.x == 3 && body->parts[1].position.x == 6);
    register_body_motion(body, &motion, 1.5F, NULL, 2, NULL);
    assert(!level && last_rotation == 5);
    assert(body->parts[0].bounds.radius == 4);
    assert(((CapsuleBounds *)body->parts[1].shape)->radius == 4);
    assert(body->parts[1].bounds.radius == 12);
    assert(((Vec3 *)body->parts[2].shape)[0].y == -4);
    register_body_track(body, &track, 2.5F, NULL, 3, NULL);
    assert(last_rotation == 40 && !level);
    assert(body->parts[0].previous.x == 6 && body->parts[0].position.x == 7);
    /* a Motion's Y scale also multiplies matrix[3][3], which scales each
     * sphere and capsule radius. a KeyMotion's scale key scales the points
     * only */
    assert(body->parts[0].bounds.radius == 2);
    assert(((CapsuleBounds *)body->parts[1].shape)->b.y == 12);
    assert(body->parts[1].bounds.radius == 7);
    assert(((Vec3 *)body->parts[2].shape)[0].y == -6);
    register_body(body, NULL, 4);
    assert(pair_count == 4 && pair_entries[0][3].shape == body);
#ifdef NONMATCHING
    assert(transform_body_motion(body, &motion, -1));
    assert(last_rotation == -2);
    assert(transform_body_motion(body, &motion, 2.5F));
    assert(last_rotation == 5);
    assert(transform_body_track(body, &track, 8.5F));
    assert(last_rotation == 40);
    register_body_motion(body, &motion, 0x1p32F, NULL, 5, NULL);
    assert(pair_count == 4);
    track.frames = 0;
    register_body_track(body, &track, 0, NULL, 5, NULL);
    assert(pair_count == 4);
#endif
    clear_pair();
    free_body(body);
}

#ifdef NONMATCHING
static void test_invalid_parts(void)
{
    unsigned size;
    BoundingSphere sphere = {0};
    CollisionModel bad = {.type = 99};
    CollisionModel root = {.child = &bad};
    Vec3 vertices[2] = {0};
    short indices[] = {0, 2};
    Face face = {.indices = indices};
    Geometry shape = {vertices, &face, 2, 1};

    assert(!create_body(0, 0, 0, &root));
    assert(!create_collision_group(&root));
    bad.type = COLLISION_MESH;
    assert(!create_collision_group(&root));
    bad.shape = &shape;
    assert(!create_collision_group(&root));
    indices[1] = 1;
    size = ~0U - 8;
    size_collision_parts(&root, &size);
    assert(!size);

    bad.type = SHAPE_SPHERE;
    bad.shape = &sphere;
    size = ~0U - 8;
    size_body_parts(&root, &size);
    assert(!size);

    fail_allocation = 1;
    assert(!create_body(0, 0, 0, &root));
    bad.type = SHAPE_NONE;
    assert(!create_collision_group(&root));
    fail_allocation = 0;
}
#endif

int main(void)
{
#ifdef NONMATCHING
    test_invalid_parts();
#endif
    test_moving_faces();
    test_body_parts();
    assert(!allocations && !level);
    return 0;
}
