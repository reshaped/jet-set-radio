#ifdef NDEBUG
#error "the motion test requires assertions"
#endif
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "motion/key_draw.h"
#include "motion/allocate.h"
#include "motion/camera.h"
#include "motion/discrete.h"
#include "motion/layers.h"
#include "motion/add.h"
#include "motion/fade.h"
#include "motion/mix.h"
#include "motion/expand.h"
#include "motion/uv.h"
#include "motion/projected.h"
#include "stages/draw.h"

/* Select the Dreamcast walker after loading the host matrix declarations. */
#if SHINE_SCENERY
#define DREAMCAST 1
#endif
#include "motion/discrete.c"
#undef DREAMCAST

#define ANGLE_CHANNELS (CHANNEL_POSITION | CHANNEL_ROTATION | CHANNEL_SCALE)
#define QUATERNION_CHANNELS                                                    \
    (CHANNEL_POSITION | CHANNEL_QUATERNION | CHANNEL_SCALE)
#define SHORT_ANGLE_CHANNELS                                                   \
    (CHANNEL_POSITION | CHANNEL_SHORT_ANGLES | CHANNEL_SCALE)

#ifdef NONMATCHING
#include "midpoint.h"
NJS_VERTEX_BUF *_nj_vertex_buf_;
int _nj_vertex_num_;
static int midpoint;

int port_is_midpoint(void)
{
    return midpoint;
}
#endif

float view_tangent, view_distance;

static int level, easy_draws, matrix_reads;
static int pushes, scaled_radii, simple_draws;
/* the matrix stubs keep only the x translation at each stack level */
static float matrix_x[4];
static float drawn_x, scale_x;
static int toon_draws, shadows, warnings;
static Angles rotation;
static Quaternion quat;

int njPushMatrixEx(void)
{
    if (level == 3) {
        return 0;
    }
    ++pushes;
    matrix_x[level + 1] = matrix_x[level];
    ++level;
    return 1;
}

int njPopMatrixEx(void)
{
    assert(level > 0);
    --level;
    return 1;
}

#ifdef NONMATCHING
void njGetMatrix(NinjaMatrix *matrix)
{
    ++matrix_reads;
    (*matrix)[12] = matrix_x[level];
}
#else
void njGetMatrix(float matrix[4][4])
{
    ++matrix_reads;
    matrix[3][0] = matrix_x[level];
}
#endif

void njCalcPoint(float matrix[4][4], Vec3 *src, Vec3 *dst)
{
    assert(!matrix);
    *dst = *src;
    dst->x += matrix_x[level];
}

static int alloc_fails;
void *syMalloc(unsigned size)
{
    return alloc_fails ? NULL : malloc(size);
}

void njAddVector(Vec3 *dst, Vec3 *src)
{
    dst->x += src->x;
    dst->y += src->y;
    dst->z += src->z;
}

float njUnitVector(Vec3 *v)
{
    float len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x /= len;
    v->y /= len;
    v->z /= len;
    return len;
}

void njCalcPoints(void *matrix, Vec3 *src, Vec3 *dst, int count)
{
    int i;
    for (i = 0; i < count; ++i) {
        dst[i].x = src[i].x + matrix_x[level];
    }
}

void njTranslateEx(Vec3 *position)
{
    matrix_x[level] += position->x;
}
void njScaleEx(Vec3 *scale)
{
    scale_x = scale->x;
}
void njRotateEx(Angles *a, int order)
{
    rotation = *a;
}
void njRotateXYZ(float (*matrix)[16], int x, int y, int z)
{
    assert(!matrix);
    rotation = (Angles){x, y, z};
}

void njQuaternionEx(Quaternion *q)
{
    quat = *q;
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
float game_sqrt(float n)
{
    return sqrtf(n);
}
void transform_point(Vec3 *in, Vec3 *out)
{
    *out = *in;
}
float transform_radius(float r)
{
    ++scaled_radii;
    return r;
}

void njCnkEasyDrawModel(Mesh *mesh)
{
    drawn_x = matrix_x[level];
    ++easy_draws;
}
void njCnkSimpleDrawModel(Mesh *mesh)
{
    drawn_x = matrix_x[level];
    ++simple_draws;
}
#ifdef NONMATCHING
static int open, batches;

void njGetkmPointer(void)
{
    assert(!open);
    open = 1;
    ++batches;
}
#if SHINE_SCENERY
void begin_toon_draw(void)
{
    njGetkmPointer();
}
#endif
void njSetkmPointer(void)
{
    assert(open);
    open = 0;
}
int _njCnkSimpleDrawModel(Mesh *mesh)
{
    assert(open);
    njCnkSimpleDrawModel(mesh);
    return 0;
}
int _njCnkEasyDrawModel(Mesh *mesh)
{
    assert(open);
    njCnkEasyDrawModel(mesh);
    return 0;
}
#endif

void njCnkDrawModel(Mesh *mesh)
{
    assert(0);
}
void draw_toon_model(Mesh *mesh)
{
    ++toon_draws;
    drawn_x = matrix_x[level];
}
#ifdef NONMATCHING
static float joint_x[3];
static int joints, vector_samples;

void draw_toon_joint(void *mesh)
{
    assert(open);
    draw_toon_model(mesh);
    if (joints < 3) {
        joint_x[joints] = drawn_x;
    }
    ++joints;
}
#endif
void njCnkModDrawModel(Mesh *mesh)
{
    assert(0);
}
void draw_extruded_shadow(Mesh *mesh)
{
    ++shadows;
    drawn_x = matrix_x[level];
}
void draw_rotated_mesh(Mesh *mesh)
{
    assert(0);
}

void interpolate_vector(Vec3 *out, Vec3 *a, Vec3 *b, float weight)
{
#ifdef NONMATCHING
    ++vector_samples;
#endif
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

void njPrintC(int location, const char *message)
{
    assert(location == 0xa000a && strstr(message, "Motion Type"));
    ++warnings;
}

static void test_key_renderers(void)
{
    Mesh mesh = {0};
    Model child = {.mesh = &mesh, .position = {3, 0, 0}};
    Model parent = {.position = {1, 0, 0}, .child = &child};
    VectorKey keys[] = {
        {0, {2, 0, 0}}, {1, {6, 0, 0}}, {2, {10, 0, 0}}, {3, {14, 0, 0}}};
    RotationKey turns[] = {
        {0, {0, 0, 0}}, {1, {12, 0, 0}}, {2, {24, 0, 0}}, {3, {36, 0, 0}}};
    PositionTrack pos[] = {{keys, 4}, {0}};
    RotationTrack rot[] = {{keys, NULL, 4, 0}, {NULL, turns, 0, 4}};
    ScaleTrack full[] = {{keys, NULL, NULL, 4, 0, 0},
                         {NULL, turns, keys, 0, 4, 4}};
    KeyMotion motion = {pos, 4, CHANNEL_POSITION, 0};
#ifdef NONMATCHING
    int before = batches;
#endif

    draw_key_motion(&parent, &motion, 1.5F);
    assert(!level && toon_draws == 1 && drawn_x == 11);
    motion.tracks = rot;
    motion.channels = CHANNEL_POSITION | CHANNEL_ROTATION;
    jtCnkShadowDrawMotion(&parent, &motion, 3.25F);
    assert(!level && shadows == 1 && drawn_x == 14 && rotation.x == 27);
    child.flags = MODEL_UNIT_POSITION;
    motion.tracks = full;
    motion.channels = ANGLE_CHANNELS;
    draw_key_motion(&parent, &motion, 2);
    assert(!level && toon_draws == 2 && drawn_x == 10 && scale_x == 10 &&
           rotation.x == 24);

    motion.interpolation = KEY_SPLINE << KEY_INTERPOLATION_SHIFT;
    jtCnkShadowDrawMotion(&parent, &motion, 0.5F);
    assert(!level && shadows == 2 && fabsf(drawn_x - 4.5F) < 0.001F);
    draw_key_motion(&parent, &motion, 1.5F);
    assert(!level && toon_draws == 3 && fabsf(drawn_x - 8) < 0.001F);
    assert(scale_x == drawn_x && rotation.x == 17);
    draw_key_motion(&parent, &motion, 2.5F);
    assert(!level && toon_draws == 4 && fabsf(drawn_x - 11.5F) < 0.001F);
    draw_key_motion(&parent, &motion, 3.5F);
    assert(!level && toon_draws == 5 && drawn_x == 8 && scale_x == 8 &&
           rotation.x == 18);

    motion.channels = KEY_CHANNEL_COUNT;
    draw_key_motion(&parent, &motion, 0);
    jtCnkShadowDrawMotion(&parent, &motion, 0);
    assert(toon_draws == 5 && shadows == 2 && warnings == 1 && !level);
#if defined(NONMATCHING) && SHINE_SCENERY
    assert(!open && batches == before + 5);
#elif defined(NONMATCHING)
    assert(!open && batches == before);
#endif
    draw_shadow_object(&parent);
    assert(shadows == 3 && drawn_x == 4 && !level);
}

static void test_poses(void)
{
    Mesh mesh = {0};
    Model child = {.mesh = &mesh, .position = {7, 0, 0}};
    Model root = {.child = &child};
    struct {
        PoseHeader header;
        PoseTrack tracks[2];
        struct {
            Vec3 position;
            Angles rotation;
            Vec3 scale;
        } joints[2];
    } full = {0};
    struct {
        PoseHeader header;
        PoseTrack tracks[2];
        struct {
            Vec3 position;
            Quaternion rotation;
            Vec3 scale;
        } joints[2];
    } quaternion = {0};
    struct {
        PoseHeader header;
        PoseTrack tracks[2];
        struct {
            Vec3 position;
            ShortAngles rotation;
            short pad;
            Vec3 scale;
        } joints[2];
    } packed = {0};

    full.header.format = ANGLE_CHANNELS;
    full.header.count = 2;
    full.tracks[0].channels = CHANNEL_POSITION;
    full.tracks[1].channels = CHANNEL_ROTATION | CHANNEL_SCALE;
    full.joints[0].position.x = 5;
    full.joints[1].rotation.y = 270;
    full.joints[1].scale.x = 4;
    assert(draw_pose(&root, &full.header, MESH_TOON));
    assert(!level && drawn_x == 12 && rotation.y == 270 && scale_x == 4);

    quaternion.header.format = QUATERNION_CHANNELS;
    quaternion.header.count = 2;
    quaternion.tracks[1].channels = CHANNEL_POSITION | CHANNEL_QUATERNION;
    quaternion.joints[1].position.x = 11;
    quaternion.joints[1].rotation.w = -1;
    assert(draw_pose(&root, &quaternion.header, MESH_TOON));
    assert(!level && drawn_x == 11 && quat.w == -1);

    packed.header.format = SHORT_ANGLE_CHANNELS;
    packed.header.count = 2;
    packed.tracks[1].channels = CHANNEL_SHORT_ANGLES | CHANNEL_SCALE;
    packed.joints[1].rotation = (ShortAngles){-1, 1024, -32768};
    packed.joints[1].pad = 1234;
    packed.joints[1].scale.x = 3;
    child.flags = MODEL_UNIT_POSITION;
    assert(draw_pose(&root, &packed.header, MESH_TOON));
    assert(!level && drawn_x == 0 && rotation.x == -1 && rotation.y == 1024);
    assert(rotation.z == -32768 && scale_x == 3);
}

static void test_camera(void)
{
    Camera camera = {.near_clip = 2, .far_clip = 500, .angle = 123}, out;
    VectorKey positions[] = {{10, {1, 0, 0}}, {11, {5, 0, 0}}, {12, {7, 0, 0}}};
    VectorKey targets[] = {{20, {1, 0, 4}}, {21, {5, 0, 4}}, {22, {7, 4, 0}}};
    CameraAngleKey rolls[] = {{0, 65530}, {1, 6}};
    CameraAngleKey angles[] = {{3, 100}, {4, 65500}};
    CameraKeys keys = {positions, targets, rolls, angles, 3, 3, 2, 2};
    const unsigned channels = CAM_CHANNEL_POSITION | CAM_CHANNEL_TARGET |
                              CAM_CHANNEL_ROLL | CAM_CHANNEL_ANGLE;
    KeyMotion motion = {&keys, 3, channels, 0};
    Vec3 offset = {10, 0, 0};

    njPushMatrixEx();
    njTranslateEx(&offset);
    sample_camera(&camera, &motion, &out, 0.5F);
    assert(out.position.x == 13 && out.direction.x == 0 &&
           out.direction.z == 1);
    assert(out.roll == 65536 && out.angle == 32);
    assert(out.near_clip == 2 && out.far_clip == 500);
    sample_camera(&camera, &motion, &out, 2.25F);
    assert(out.position.x == 17 && out.direction.y == 1 &&
           out.direction.z == 0);
    assert(out.roll == 6 && out.angle == 65500);
    keys.angles = NULL;
    sample_camera(&camera, &motion, &out, 1);
    assert(out.angle == 123 && out.position.x == 15);
    njPopMatrixEx();
}

static void test_frames(void)
{
    Motion motion = {0, 10, 0};
    float frame = 9;
    assert(!advance_motion(&motion, &frame, 1.25F, MOTION_LOOP) &&
           frame == 0.25F);
    assert(!advance_motion(&motion, &frame, -1, MOTION_LOOP) && frame == 9.25F);
    assert(advance_motion(&motion, &frame, 1, MOTION_CLAMP) && frame == 9);
    assert(advance_motion(&motion, &frame, -12, MOTION_CLAMP) && frame == 0);
    assert(!advance_motion_range(&motion, &frame, 14, MOTION_LOOP, 2, 7) &&
           frame == 4);
    assert(!advance_motion_range(&motion, &frame, -13, MOTION_LOOP, 2, 7) &&
           frame == 6);
    assert(advance_motion_range(&motion, &frame, 2, MOTION_CLAMP, 2, 7) &&
           frame == 7);
}

static void test_tracks(void)
{
    Mesh mesh = {0};
    Model parent = {0}, child = {0};
    Vec3 position[] = {{2, 0, 0}, {6, 0, 0}};
    Angles a[] = {{10, 0, 0}, {30, 0, 0}};
    ShortAngles s[] = {{-30, 0, 0}, {10, 0, 0}};
    Quaternion q[] = {{1, 0, 0, 0}, {0, 1, 0, 0}};
    MotionTrack tracks[] = {{CHANNEL_POSITION, position, 0, 0},
                            {CHANNEL_ROTATION, 0, a, 0}};
    Motion motion = {CHANNEL_POSITION | CHANNEL_ROTATION, 2, tracks};
    float matrix[4][4];
    JointMatrix captures[] = {{1, matrix}, {-1, 0}};
    Vec3 src = {8, 0, 0}, dst;
    JointPoints points[] = {{1, 1, &src, &dst}, {-1, 0, 0, 0}},
                *targets = points;
    parent.child = &child;
    child.position.x = 3;
    child.mesh = &mesh;
    draw_motion(&parent, &motion, 0.25F, MESH_EASY);
    assert(!level && easy_draws == 1 && rotation.x == 15);
    motion_matrices(&parent, &motion, 1.25F, captures);
    assert(!level && matrix_reads == 1 && matrix[3][0] == 8);
    tracks[1].channels = CHANNEL_SHORT_ANGLES;
    tracks[1].rotations = s;
    motion.index = CHANNEL_POSITION | CHANNEL_SHORT_ANGLES;
    motion_render_points(&parent, &motion, 0.5F, MESH_EASY, &targets);
    assert(targets == points);
    assert(!level && easy_draws == 2 && dst.x == 15 && rotation.x == -10);
    tracks[1].channels = CHANNEL_QUATERNION;
    tracks[1].rotations = q;
    motion.index = CHANNEL_POSITION | CHANNEL_QUATERNION;
    draw_motion(&parent, &motion, 0.75F, MESH_EASY);
#ifdef NONMATCHING
    assert(!level && easy_draws == 3 &&
           fabsf(quat.w - 0.25F / sqrtf(0.625F)) < 1e-5F &&
           fabsf(quat.x - 0.75F / sqrtf(0.625F)) < 1e-5F);
#else
    assert(!level && easy_draws == 3 && quat.w == 0.25F && quat.x == 0.75F);
#endif
}

#ifdef NONMATCHING
#if SHINE_SCENERY
static void test_short_chain(void)
{
    Mesh mesh = {0};
    Model tail = {.mesh = &mesh};
    Model right = {.mesh = &mesh, .position = {5}};
    Model leaf = {.flags = MODEL_HIDE, .mesh = &mesh, .position = {4}};
    Model left = {.position = {3}, .child = &leaf, .sibling = &right};
    Model spine = {
        .flags = MODEL_SKIP_CHILDREN, .position = {2}, .child = &left};
    Model root = {.position = {1}, .child = &spine, .sibling = &tail};
    Vec3 shifts[] = {{0}, {12}};
    MotionTrack tracks[] = {[5] = {CHANNEL_POSITION, shifts}};
    Motion motion = {CHANNEL_POSITION | CHANNEL_SHORT_ANGLES, 2, tracks};
    int before = batches, shadow = shadows, simple = simple_draws;

    pushes = joints = 0;
    assert(draw_motion(&root, &motion, 1, MESH_TOON));
    assert(!open && !level && batches == before + 1 && pushes == 4);
    assert(joints == 3 && joint_x[0] == 10 && joint_x[1] == 8 &&
           joint_x[2] == 12);
    assert(draw_motion(&root, &motion, 1, MESH_SHADOW));
    assert(!open && !level && batches == before + 1 && shadows == shadow + 3);
    assert(draw_motion(&root, &motion, 1, MESH_SIMPLE));
    assert(!open && !level && batches == before + 2 &&
           simple_draws == simple + 3);
    simple_draws = simple;

    /* The last slot fits the spine but neither branch. The root's sibling
     * still needs its own position key. */
    assert(njPushMatrixEx() && njPushMatrixEx());
    matrix_x[level] = 20;
    joints = 0;
    assert(draw_motion(&root, &motion, 1, MESH_TOON));
    assert(!open && level == 2 && matrix_x[level] == 20);
    assert(joints == 1 && joint_x[0] == 32);
    assert(njPopMatrixEx() && njPopMatrixEx());
}
#endif

static void test_joint_draw(void)
{
    Mesh mesh = {0};
    Model child = {.mesh = &mesh, .position = {3, 0, 0}};
    Model sibling = {
        .flags = MODEL_UNIT_ROTATION, .mesh = &mesh, .position = {1, 0, 0}};
    Model root = {.mesh = &mesh, .child = &child, .sibling = &sibling};
    Vec3 positions[] = {{2, 0, 0}, {6, 0, 0}};
    ShortAngles turns[] = {{32767, 0, 0}, {-32768, -1, 10}};
    MotionTrack tracks[] = {
        {CHANNEL_POSITION, positions}, {CHANNEL_SHORT_ANGLES, 0, turns}, {0}};
    Motion motion = {CHANNEL_POSITION | CHANNEL_SHORT_ANGLES, 2, tracks};
    int before = batches;

    joints = vector_samples = 0;
    assert(draw_motion(NULL, &motion, 0.5F, MESH_TOON));
    assert(draw_motion_frame(NULL, &motion, 0, MESH_TOON));
    assert(!open && batches == before);
    assert(draw_motion(&root, &motion, 1.0F, MESH_TOON));
    assert(!open && !level && batches == before + 1 && joints == 3);
    assert(joint_x[0] == 6 && joint_x[1] == 9 && joint_x[2] == 1);
    assert(!vector_samples && rotation.x == -32768 && rotation.y == -1);
    joints = 0;
    assert(draw_motion(&root, &motion, 1.5F, MESH_TOON));
    assert(!open && !level && batches == before + 2 && joints == 3);
    assert(joint_x[0] == 4 && joint_x[1] == 7 && joint_x[2] == 1);
    assert(vector_samples == 1 && rotation.x == -32768 && rotation.z == 5);

    Quaternion keys[] = {{1, 0, 0, 0}, {2, 3, -1, 4}};
    tracks[1] = (MotionTrack){CHANNEL_QUATERNION, 0, keys};
    motion.index = CHANNEL_POSITION | CHANNEL_QUATERNION;
    assert(draw_motion(&root, &motion, 1.0F, MESH_EASY));
#if SHINE_SCENERY
    assert(!open && !level && batches == before + 3);
#else
    assert(!open && !level && batches == before + 2);
#endif
    assert(!memcmp(&quat, &keys[1], sizeof quat));

#if SHINE_SCENERY
    int simple = simple_draws;
    assert(draw_motion(&root, &motion, 0.5F, MESH_SIMPLE));
    assert(!open && !level && batches == before + 4 &&
           simple_draws == simple + 3);

    Vec3 p = {1, 0, 0}, out;
    JointPoints list[] = {{1, 1, &p, &out}, {-1}};
    JointPoints *targets = list;
    vector_samples = 0;
    assert(motion_render_points(&root, &motion, 1, MESH_SIMPLE, &targets));
    assert(!open && !level && batches == before + 5 &&
           simple_draws == simple + 6);
    assert(targets == list && out.x == 10 && !vector_samples);
    simple_draws = simple;

    int shadow = shadows;
    assert(draw_motion_frame(&root, &motion, 1, MESH_SHADOW));
    assert(!open && !level && batches == before + 5 && shadows == shadow + 3);

    /* A baked short rotation keeps its signed angles. Only the fractional
     * sample across the loop boundary needs position and scale blends. */
    motion.index = CHANNEL_POSITION | CHANNEL_SHORT_ANGLES | CHANNEL_SCALE;
    tracks[1] = (MotionTrack){CHANNEL_SHORT_ANGLES | CHANNEL_SCALE, 0, turns,
                              positions};
    assert(motion_points(&root, &motion, 1, &targets));
    assert(targets == list && out.x == 10 && !vector_samples);
    assert(rotation.x == -32768 && rotation.y == -1 && scale_x == 6);
    assert(motion_points(&root, &motion, 1.5F, &targets));
    assert(targets == list && out.x == 8 && vector_samples == 2);
    assert(rotation.x == -32768 && rotation.z == 5 && scale_x == 4);
#endif
}
#endif

static void test_frame_layers(void)
{
    Mesh mesh = {0};
    Model child = {.mesh = &mesh, .position = {3, 0, 0}};
    Model parent = {.child = &child};
    Vec3 positions[] = {{2, 0, 0}, {6, 0, 0}};
    Vec3 shifts[] = {{10, 0, 0}, {18, 0, 0}};
    Angles a[] = {{10, 0, 0}, {30, 0, 0}};
    ShortAngles s[] = {{-30, -1, 1}, {10, 1, -1}};
    Quaternion q[] = {{1, 0, 0, 0}, {0, 1, 0, 0}};
    MotionTrack tracks[] = {
        {CHANNEL_POSITION, positions},
        {CHANNEL_ROTATION | CHANNEL_SCALE, 0, a, positions}};
    MotionTrack layers[] = {{CHANNEL_POSITION, shifts},
                            {CHANNEL_SCALE, 0, 0, shifts}};
    Motion base = {ANGLE_CHANNELS, 2, tracks},
           overlay = {CHANNEL_POSITION | CHANNEL_SCALE, 2, layers};
    int before = toon_draws;

    assert(draw_motion_frame(&parent, &base, 1, MESH_TOON));
    assert(!level && drawn_x == 9 && rotation.x == 30 && scale_x == 6);
    assert(
        draw_layered_motion(&parent, &base, 0.25F, &overlay, 1.25F, MESH_TOON));
    assert(!level && drawn_x == 19 && rotation.x == 15 && scale_x == 16);

    tracks[1].channels = CHANNEL_SHORT_ANGLES;
    tracks[1].rotations = s;
    base.index = CHANNEL_POSITION | CHANNEL_SHORT_ANGLES;
    draw_motion_frame(&parent, &base, 0, MESH_TOON);
    assert(!level && drawn_x == 5 && rotation.x == -30 && rotation.y == -1);
    layers[0].channels = 0;
    draw_layered_motion(&parent, &base, 1.75F, &overlay, 0.5F, MESH_TOON);
    assert(!level && drawn_x == 6 && rotation.x == -20 && scale_x == 14);

    tracks[1].channels = CHANNEL_QUATERNION;
    tracks[1].rotations = q;
    base.index = CHANNEL_POSITION | CHANNEL_QUATERNION;
    draw_motion_frame(&parent, &base, 1, MESH_TOON);
    assert(!level && drawn_x == 9 && quat.w == 0 && quat.x == 1);
    assert(toon_draws == before + 5);
}

static void test_baked_frames(void)
{
    Mesh mesh = {0};
    Model child = {.mesh = &mesh, .position = {3, 0, 0}, .rotation = {2, 0, 0}};
    Model parent = {.child = &child};
    Vec3 pos[] = {{2, 0, 0}, {6, 0, 0}}, shift[] = {{10, 0, 0}, {18, 0, 0}};
    Angles turns[] = {{10, 0, 0}, {30, 0, 0}}, angles[2];
    ShortAngles spins[] = {{-30, -1, 2}, {10, -5, 4}}, shorts[2] = {{8}};
    Quaternion quats[] = {{1, 0, 0, 0}, {0, 1, 0, 0}};
    Vec3 positions[2] = {{8}}, scales[2];
    MotionTrack tracks[] = {{CHANNEL_POSITION, pos},
                            {CHANNEL_ROTATION, 0, turns}};
    MotionTrack layers[] = {{CHANNEL_POSITION, shift},
                            {CHANNEL_SCALE, 0, 0, shift}};
    MotionTrack result[] = {{ANGLE_CHANNELS, positions},
                            {ANGLE_CHANNELS, 0, angles, scales}};
    Motion base = {CHANNEL_POSITION | CHANNEL_ROTATION, 2, tracks},
           overlay = {CHANNEL_POSITION | CHANNEL_SCALE, 2, layers},
           out = {ANGLE_CHANNELS, 2, result};
    MotionState a = {tracks, 0, 1, 0.5F, MESH_TOON},
                b = {layers, 1, 0, 0.25F, MESH_TOON};

    assert(bake_layers(&parent, &out, 1, &base, 0.5F, &overlay, 1.25F));
    assert(!level && result[0].channels == CHANNEL_POSITION &&
           result[1].channels == (CHANNEL_ROTATION | CHANNEL_SCALE));
    assert(positions[0].x == 8 && positions[1].x == 16 && angles[1].x == 20);
    assert(scales[1].x == 16);

    child.flags = MODEL_UNIT_SCALE;
    assert(draw_motion_fade(&parent, &base, &overlay, 0.5F, 1.25F, 0.5F,
                            MESH_TOON));
    assert(!level && drawn_x == 13 && rotation.x == 11 && scale_x == 8.5F);
    draw_motion_fade(&parent, &base, &overlay, 0.5F, 1.25F, 0, MESH_TOON);
    assert(!level && drawn_x == 7 && rotation.x == 20);
    draw_motion_fade(&parent, &base, &overlay, 0.5F, 1.25F, 1, MESH_TOON);
    assert(!level && drawn_x == 19 && rotation.x == 2);

    angles[1].x = -1;
    scales[1].x = -1;
    assert(bake_additive(&parent, &out, 1, &base, 0.5F, &overlay, 1.25F));
    assert(!level && positions[1].x == 20 && angles[1].x == 20 &&
           scales[1].x == 16);
    additive_renderers[MOTION_ANGLES](&parent, &a, &b);
    assert(!level && drawn_x == 23 && rotation.x == 20);
    assert(a.track == tracks + 2 && b.track == layers + 2);

    tracks[1].channels = 0;
    layers[1] = (MotionTrack){CHANNEL_SHORT_ANGLES, 0, spins};
    base.index = overlay.index = out.index =
        CHANNEL_POSITION | CHANNEL_SHORT_ANGLES;
    result[1] = (MotionTrack){SHORT_ANGLE_CHANNELS, 0, shorts, scales};
    bake_layers(&parent, &out, 1, &base, 0, &overlay, 0.5F);
    assert(result[1].channels == CHANNEL_SHORT_ANGLES && shorts[0].x == 8 &&
           shorts[1].x == -10);
    assert(shorts[1].y == -3 && shorts[1].z == 3);
    bake_additive(&parent, &out, 1, &base, 0, &overlay, 0.5F);
    assert(!level && shorts[1].x == -8 && shorts[1].y == -3 &&
           shorts[1].z == 3);
    draw_motion_fade(&parent, &base, &overlay, 0, 0.5F, 0.5F, MESH_TOON);
    assert(!level && rotation.x == -4);

    base.index = overlay.index = CHANNEL_POSITION | CHANNEL_QUATERNION;
    tracks[1] = layers[1] = (MotionTrack){CHANNEL_QUATERNION, 0, quats};
    draw_motion_fade(&parent, &base, &overlay, 0, 1, 0.25F, MESH_TOON);
#ifdef NONMATCHING
    assert(!level && fabsf(quat.w - 0.75F / sqrtf(0.625F)) < 1e-5F &&
           fabsf(quat.x - 0.25F / sqrtf(0.625F)) < 1e-5F);
#else
    assert(!level && quat.w == 0.75F && quat.x == 0.25F);
#endif
}

static void test_uv_duration(void)
{
    UvStep steps[] = {{0, 0, 3}, {0, 0, 4}, {0, 0, 1},
                      {0, 0, 6}, {0, 0, 2}, {1, -1, 5}};
    UvTrack track = {0};
    UvAnimation animation = {&track, 1};
    short polygons[] = {8, 0, 65, 5, 1, 1, 0, 3, 7, 0xff};
    Mesh mesh = {.polygons = polygons};
    Model model = {.mesh = &mesh};
    int total = 0;

    track.count = -1;
    assert(uv_track_duration(&track) == 0);
    track.count = 0;
    assert(uv_track_duration(&track) == 0);
    track.steps = steps;
    while (track.count < 6) {
        total += steps[track.count++].duration;
        assert(uv_track_duration(&track) == total);
    }
    track.timer = total - 1;
    update_uv_animation(NULL, &animation);
    assert(track.timer == total);
#ifdef NONMATCHING
    midpoint = 1;
    update_uv_animation(&model, &animation);
    assert(track.timer == total && polygons[7] == 3 && polygons[8] == 7);
    midpoint = 0;
#endif
    update_uv_animation(&model, &animation);
    assert(track.timer == 0 && polygons[7] == 4 && polygons[8] == 6);
}

static void test_expand(void)
{
    VectorKey pos[] = {{0, {3}}, {2, {5}}, {4, {7}}, {8, {9}}};
    RotationKey rot[] = {{0, {30}}, {1, {40}}, {4, {50}}};
    QuaternionKey quat_keys[] = {{0, {1}}, {1, {0, 1}}, {2, {0}}};
    VectorKey scales[] = {
        {0, {10, 11, 12}}, {1, {20, 21, 22}}, {4, {30, 31, 32}}};
    PositionTrack positions[] = {{pos, 3}, {0}};
    RotationTrack rotations[] = {{pos, rot, 3, 3}};
    ScaleTrack scaled[] = {{pos, rot, scales, 3, 3, 3}, {0}};
    QuaternionTrack quaternions[] = {{pos, quat_keys, 4, 3}};
    QuaternionScaleTrack scaled_quats[] = {{pos, quat_keys, scales, 3, 3, 3},
                                           {0}};
    KeyMotion keys = {positions, 4, CHANNEL_POSITION, 0};
    Motion *motion;
    Angles *angles;

    motion = track_expanders[0](&keys, 2);
    assert(motion && motion->index == CHANNEL_POSITION && motion->frames == 4);
    assert(motion->tracks[0].channels == CHANNEL_POSITION &&
           !motion->tracks[1].channels);
    assert(motion->tracks->positions[1].x == 3 &&
           motion->tracks->positions[2].x == 5);
    free(motion);

    keys.tracks = rotations;
    motion = track_expanders[1](&keys, 1);
    assert(motion && motion->index == (CHANNEL_POSITION | CHANNEL_ROTATION) &&
           motion->tracks->channels == (CHANNEL_POSITION | CHANNEL_ROTATION));
    angles = motion->tracks->rotations;
    assert(angles[0].x == 30 && angles[1].x == 40 && angles[3].x == 40);
    free(motion);

    /* the original expand_scales copies the position key its position loop
     * stopped on, here pos[2], into every scale frame. the port copies the
     * scale keys */
    keys.tracks = scaled;
    motion = track_expanders[2](&keys, 2);
    assert(motion && motion->index == ANGLE_CHANNELS && motion->frames == 4);
    assert(motion->tracks[0].channels == ANGLE_CHANNELS &&
           !motion->tracks[1].channels);
    angles = motion->tracks->rotations;
    assert(angles[0].x == 30 && angles[3].x == 40);
    assert(motion->tracks->positions[3].x == 5);
    for (int i = 0; i < motion->frames; ++i) {
#ifdef NONMATCHING
        assert(motion->tracks->scales[i].x == (i ? 20 : 10));
#else
        assert(motion->tracks->scales[i].x == 7);
#endif
    }
    free(motion);

    keys.tracks = quaternions;
    keys.frames = 2;
    motion = track_expanders[3](&keys, 1);
    assert(motion && motion->index == (CHANNEL_POSITION | CHANNEL_QUATERNION) &&
           motion->tracks->channels == (CHANNEL_POSITION | CHANNEL_QUATERNION));
#ifdef NONMATCHING
    assert(motion->tracks->positions[1].x == 3);
#else
    /* the original expand_quaternions steps its position key every frame,
     * and again at each key's frame. frame 1 then copies pos[1] */
    assert(motion->tracks->positions[1].x == 5);
#endif
    assert(((Quaternion *)motion->tracks->rotations)[1].x == 1);
    free(motion);

    keys.tracks = scaled_quats;
    motion = track_expanders[4](&keys, 2);
    assert(motion && motion->index == QUATERNION_CHANNELS &&
           motion->frames == 2);
    assert(motion->tracks[0].channels == QUATERNION_CHANNELS &&
           !motion->tracks[1].channels);
    assert(((Quaternion *)motion->tracks->rotations)[1].x == 1);
    assert(motion->tracks->positions[1].x == 3);
#ifdef NONMATCHING
    assert(motion->tracks->scales[0].x == 10 &&
           motion->tracks->scales[1].x == 20);
#else
    /* the original expand_quaternion_scales copies the position key its
     * position loop stopped on, here pos[1], into every scale frame */
    assert(motion->tracks->scales[0].x == 5 &&
           motion->tracks->scales[1].x == 5);
#endif
    free(motion);
}

static void test_quaternion_copy(void)
{
    Model child = {0}, sibling = {0};
    Model root = {.child = &child, .sibling = &sibling};
    Vec3 positions[2] = {{2}, {4}}, scales[2] = {{3}, {6}};
    Quaternion rotations[2] = {{1}, {0, 1, 2, 3}};
    Vec3 new_pos[3][3] = {0}, new_scale[3][3] = {0};
#ifdef NONMATCHING
    Quaternion new_quat[3][3] = {0};
    MotionTrack source[] = {{QUATERNION_CHANNELS, positions, rotations, scales},
                            {CHANNEL_QUATERNION, 0, rotations, 0},
                            {CHANNEL_QUATERNION, positions, rotations, scales}};
    MotionTrack dest[] = {
        {0, new_pos[0], new_quat[0], new_scale[0]},
        {ANGLE_CHANNELS, new_pos[1], new_quat[1], new_scale[1]},
        {QUATERNION_CHANNELS, new_pos[2], new_quat[2], new_scale[2]}};
#else
    Angles turns[2] = {{10}, {20}};
    Quaternion new_quat[2][3] = {0};
    Angles new_turns[3] = {0};
    MotionTrack source[] = {{QUATERNION_CHANNELS, positions, rotations, scales},
                            {CHANNEL_ROTATION, 0, turns, 0},
                            {CHANNEL_QUATERNION, positions, rotations, scales}};
    MotionTrack dest[] = {
        {0, new_pos[0], new_quat[0], new_scale[0]},
        {ANGLE_CHANNELS, new_pos[1], new_turns, new_scale[1]},
        {QUATERNION_CHANNELS, new_pos[2], new_quat[1], new_scale[2]}};
#endif
    Motion in = {QUATERNION_CHANNELS, 2, source},
           out = {QUATERNION_CHANNELS, 3, dest};

    assert(copy_motion_frame(&root, &out, 2, &in, 1));
    assert(dest[0].channels == QUATERNION_CHANNELS && new_pos[0][2].x == 4 &&
           new_scale[0][2].x == 6);
    assert(new_quat[0][1].z == 0 && new_quat[0][2].z == 3);
#ifdef NONMATCHING
    /* the port copies the child with copy_quaternions too, which trades its
     * CHANNEL_ROTATION for CHANNEL_QUATERNION */
    assert(dest[1].channels == CHANNEL_QUATERNION && new_quat[1][2].z == 3);
    assert(dest[2].channels == CHANNEL_QUATERNION && new_quat[2][2].y == 2);
#else
    /* the original copies the child's subtree with copy_angles. the root's
     * sibling stays with copy_quaternions */
    assert(dest[1].channels == CHANNEL_ROTATION && new_turns[2].x == 20);
    assert(dest[2].channels == CHANNEL_QUATERNION && new_quat[1][2].y == 2);
#endif
    assert(new_pos[2][2].x == 0 && new_scale[2][2].x == 0);
}

static void test_mix(void)
{
    Model model = {.rotation = {4}, .flags = MODEL_UNIT_SCALE};
    Vec3 pos[] = {{2}, {10}}, shifts[] = {{6}, {14}}, dest[2] = {{0}};
    Angles turns[] = {{0}, {16}}, result, copied[2];
    ShortAngles spins[] = {{-16}, {8}}, shorts[2];
    MotionTrack a = {CHANNEL_POSITION | CHANNEL_ROTATION, pos, turns},
                b = {CHANNEL_POSITION | CHANNEL_SCALE, shifts, 0, shifts};
    Vec3 scales[2];
    MotionTrack dst = {ANGLE_CHANNELS, dest, copied, scales};
    Motion left = {CHANNEL_POSITION | CHANNEL_ROTATION, 2, &a},
           right = {CHANNEL_POSITION | CHANNEL_SCALE, 2, &b},
           out = {ANGLE_CHANNELS, 2, &dst};
    MotionState base = {&a, 0, 1, 0.25F}, other = {&b, 1, 0, 0.5F};
    Vec3 scale;

    assert(bake_mix(&model, &out, 1, &left, 1, &right, 0.5F, 0));
    assert(dst.channels == (CHANNEL_POSITION | CHANNEL_ROTATION) &&
           dest[1].x == 10 && copied[1].x == 16);
    assert(bake_mix(&model, &out, 1, &left, 1.75F, &right, 0.5F, 0));
    assert(dest[1].x == 4);
    assert(bake_mix(&model, &out, 1, &left, 0.25F, &right, 2, 0.5F));
    assert(dest[1].x == 5);
    assert(bake_mix(&model, &out, 0, &left, 0, &right, 1.5F, 1));
    assert(dest[0].x == 10);
    mix_rotation(&model, &result, turns, &base, 0, &other, 0.5F);
    mix_scale(&model, &scale, 0, &base, shifts, &other, 0.5F);
    assert(result.x == 4 && scale.x == 5.5F);

    left.index = CHANNEL_POSITION | CHANNEL_SHORT_ANGLES;
    a.channels = CHANNEL_POSITION | CHANNEL_SHORT_ANGLES;
    a.rotations = spins;
    assert(!copy_motion_frame(&model, &out, 1, &left, 0));
    out.index = CHANNEL_POSITION | CHANNEL_SHORT_ANGLES;
    dst = (MotionTrack){SHORT_ANGLE_CHANNELS, dest, shorts};
    assert(copy_motion_frame(&model, &out, 1, &left, 0));
    assert(dst.channels == (CHANNEL_POSITION | CHANNEL_SHORT_ANGLES) &&
           dest[1].x == 2 && shorts[1].x == -16);
    mix_short_rotation(&model, &result, spins, &base, 0, &other, 0.5F);
    assert(result.x == -3);
    left.index = MOTION_INDEX_LIMIT;
    assert(!copy_motion_frame(&model, &out, 0, &left, 1));
}

#ifdef NONMATCHING
static void test_key_bounds(void)
{
    VectorKey scales[] = {{2, {3, 2, 1}}, {7, {8, 9, 10}}};
    RotationKey turns[] = {{2, {5}}, {7, {10}}};
    ScaleTrack track = {0, turns, scales, 0, 2, 2};
    KeyMotion keys = {&track, 12, ANGLE_CHANNELS, 0};
    Model model = {.scale = {9, 9, 9}};
    unsigned mode;

    for (mode = KEY_LINEAR; mode <= KEY_SPLINE; ++mode) {
        keys.interpolation = mode << KEY_INTERPOLATION_SHIFT;
        draw_key_motion(&model, &keys, 0);
        assert(!level && scale_x == 3 && rotation.x == 5);
        draw_key_motion(&model, &keys, 4.5F);
        assert(!level && scale_x > 3 && scale_x < 8);
        draw_key_motion(&model, &keys, 9);
        assert(!level && scale_x == 8 && rotation.x == 10);
    }
    keys.interpolation = KEY_UNSUPPORTED_INTERPOLATION;
    draw_key_motion(&model, &keys, 0);
    assert(scale_x == 8);
    keys.interpolation = 0;
    track.scale_count = 0;
    draw_key_motion(&model, &keys, 4);
    assert(!level && scale_x == 9);
}

static void test_sparse_keys(void)
{
    VectorKey scale = {0, {2, 3, 4}};
    ScaleTrack track = {
        .positions = &scale, .scales = &scale, .scale_count = 1};
    KeyMotion keys = {&track, 3, ANGLE_CHANNELS, 0};
    Motion *motion = expand_scales(&keys, 1);

    assert(motion && motion->tracks->channels == CHANNEL_SCALE);
    assert(!motion->tracks->positions && motion->tracks->scales[2].z == 4);
    free(motion);
    keys.frames = 65536;
    assert(!expand_scales(&keys, 1));
    keys.frames = 65535;
    assert(!expand_scales(&keys, 65535));
}

#if SHINE_SCENERY
static void test_key_search(void)
{
    enum { COUNT = 257 };
    VectorKey positions[COUNT];
    RotationKey turns[COUNT];
    for (unsigned i = 0; i < COUNT; ++i) {
        positions[i].frame = i;
        /* Uneven gaps, a nonzero first frame and repeated times. */
        turns[i].frame = 2 + (i / 3) * 7 + (i % 3 == 2);
    }
    for (unsigned count = 2; count <= COUNT; ++count) {
        for (unsigned frame = 1; frame < count; ++frame) {
            VectorKey *key = positions;
            SEEK_KEY(key, count, frame);
            assert(key == positions + frame);
        }
        RotationKey *next = turns;
        for (unsigned frame = turns[0].frame + 1;
             frame <= turns[count - 1].frame; ++frame) {
            RotationKey *key = turns;
            while (next->frame < frame) {
                ++next;
            }
            SEEK_KEY(key, count, frame);
            assert(key == next);
        }
    }
}
#endif

static void test_projected_vertices(void)
{
    float points[8] = {1, 2, 0.5F, 0, 3, 4, 0.25F, 0};
    int vertices[] = {0, 2 << 16};
    Mesh mesh = {.vertices = vertices, .polygons = &mesh};
    _nj_vertex_buf_ = (NJS_VERTEX_BUF *)points;
    _nj_vertex_num_ = 2;

    draw_easy_depth(&mesh, -2);
    assert(points[2] == 0.25F && points[6] == 0.125F);
    motion_offset = (Vec3){1, 2, 4};
    draw_easy_offset(&mesh);
    assert(points[0] == 2 && points[1] == 4 && points[2] == 0.25F);
    assert(points[4] == 4 && points[5] == 6 && points[6] == 0.25F);
    assert(mesh.polygons == &mesh && mesh.vertices == vertices &&
           easy_draws == 4);

    draw_easy_depth(&mesh, 0);
    vertices[1] = 0;
    draw_easy_offset(&mesh);
    vertices[1] = 3 << 16;
    draw_easy_depth(&mesh, 1);
    vertices[1] = -1;
    draw_easy_offset(&mesh);
    mesh.vertices = 0;
    draw_easy_depth(&mesh, 1);
    assert(easy_draws == 4);
    easy_draws = 0;
    _nj_vertex_buf_ = 0;
    _nj_vertex_num_ = 0;
}

static void test_invalid_samples(void)
{
    Model model = {0};
    MotionTrack track = {0};
    Motion motion = {ANGLE_CHANNELS, 2, &track},
           output = {ANGLE_CHANNELS, 1, &track};
    PoseHeader pose = {0};
    float frame = 0;
    unsigned invalid[] = {0, 10, 31, 32, 127, 65535};
    unsigned i;
    for (i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
        motion.index = invalid[i];
        pose.format = invalid[i];
        assert(!allocate_motion(&model, &motion, 1));
        assert(!draw_motion(&model, &motion, 0, MESH_TOON));
        assert(!draw_motion_frame(&model, &motion, 0, MESH_TOON));
        assert(!draw_pose(&model, &pose, MESH_TOON));
        assert(!bake_mix(&model, &output, 0, &motion, 0, &output, 0, 0.5F));
        assert(!copy_motion_frame(&model, &motion, 0, &motion, 0));
    }

    motion.index = ANGLE_CHANNELS;
    assert(!draw_motion(&model, &motion, NAN, MESH_TOON));
    assert(!draw_motion(&model, &motion, -0.25F, MESH_TOON));
    assert(!draw_motion(&model, &motion, 1, MESH_MODE_COUNT));
    assert(!draw_motion_frame(&model, &motion, 2, MESH_TOON));
    assert(!copy_motion_frame(&model, &output, -1, &motion, 0));
    assert(!bake_layers(&model, &output, 1, &motion, 0, &motion, 0));
    assert(!bake_additive(&model, &output, 0, &motion, 0, &motion, INFINITY));

    assert(!advance_motion_range(&motion, &frame, 2, MOTION_LOOP, 1, 1) &&
           frame == 1);
    assert(!advance_motion_range(&motion, &frame, 1e30F, MOTION_LOOP, 0, 1));
    assert(frame >= 0 && frame <= 1);
    assert(advance_motion_range(&motion, &frame, 12, MOTION_CLAMP, -1, 23) &&
           frame == 1);
}

static void test_pose_capture(void)
{
    Model child = {0}, root = {.child = &child};
    const unsigned formats[] = {ANGLE_CHANNELS, QUATERNION_CHANNELS,
                                SHORT_ANGLE_CHANNELS};
    Motion source = {ANGLE_CHANNELS, 1, NULL};
    unsigned i;

    assert(!allocate_motion(&root, &source, 65536));
    for (i = 0; i < sizeof(formats) / sizeof(*formats); ++i) {
        Motion *motion;
        PoseHeader *pose;
        source.index = formats[i];
        motion = allocate_motion(&root, &source, 1);
        assert(motion && motion->index == source.index && motion->frames == 1);
        motion->tracks[0].channels = CHANNEL_POSITION;
        motion->tracks[0].positions[0].x = 12;
        motion->tracks[1].channels = CHANNEL_SCALE;
        motion->tracks[1].scales[0].x = 4;
        alloc_fails = 1;
        assert(!copy_motion_pose(&root, motion));
        alloc_fails = 0;
        assert(!copy_motion_pose(&child, motion));
        pose = copy_motion_pose(&root, motion);
        assert(pose && pose->count == 2 && pose->format == source.index);
        free(motion);
        scale_x = 0;
        assert(draw_pose(&root, pose, MESH_TOON) && scale_x == 4 && !level);
        free(pose);
    }
}
#endif

static void test_visible_trees(void)
{
    const unsigned unit =
        MODEL_UNIT_POSITION | MODEL_UNIT_ROTATION | MODEL_UNIT_SCALE;
    Mesh mesh = {.center = {0, 0, 5}, .radius = 1};
    Model leaf = {.flags = unit, .mesh = &mesh};
    Model branch = {.flags = MODEL_UNIT_ROTATION | MODEL_UNIT_SCALE,
                    .position = {3, 0, 0},
                    .mesh = &mesh,
                    .child = &leaf};
    Model root = {.flags = unit, .mesh = &mesh, .child = &branch};
    void (*draw[])(Model *, float) = {draw_visible_tree_easy,
                                      draw_visible_tree_simple,
                                      draw_visible_tree_scaled};
    assert(!simple_draws);
    for (int i = 0; i < 3; ++i) {
        pushes = easy_draws = simple_draws = scaled_radii = 0;
        draw[i](&root, 10);
        assert(!level && !matrix_x[0] && drawn_x == 3);
        assert(easy_draws == (i == 1 ? 0 : 3));
        assert(simple_draws == (i == 1 ? 3 : 0));
        assert(scaled_radii == (i == 2 ? 1 : 0));
#ifdef NONMATCHING
        assert(pushes == 1 && batches == i + 1 && !open);
        draw[i](&root, 1);
        assert(batches == i + 1 && !open);
#else
        assert(pushes == 3);
#endif
    }
#ifdef NONMATCHING
    easy_draws = simple_draws = 0;
    /* draw_stage_object draws without the sphere test, so meshes behind the
     * eye still draw */
    mesh.center.z = -5;
    draw_stage_object(&root);
    assert(easy_draws == 3 && !open && batches == 4);
    draw_visible_tree_easy(&leaf, 10);
    assert(easy_draws == 3 && !open && batches == 4);
    draw_stage_object(&leaf);
    assert(easy_draws == 4 && !open && batches == 5);
    mesh.center.z = 5;
    draw_visible_tree_simple(&leaf, 10);
    assert(simple_draws == 1 && !open && batches == 6);
    scaled_radii = 0;
    draw_visible_tree_scaled(&leaf, 10);
    assert(easy_draws == 5 && scaled_radii == 1 && !open && batches == 7);
    leaf.flags |= MODEL_HIDE;
    draw_stage_object(&leaf);
    assert(easy_draws == 5 && !open && batches == 7);
    leaf.flags &= ~MODEL_HIDE;
    leaf.sibling = &branch;
    branch.child = NULL;
    draw_visible_tree_easy(&leaf, 10);
    assert(easy_draws == 7 && !open && batches == 8);
#endif
}

int main(void)
{
    Vec3 center = {7, 0, 5};
#ifdef NONMATCHING
    test_projected_vertices();
    test_key_bounds();
    test_sparse_keys();
#if SHINE_SCENERY
    test_key_search();
#endif
    test_invalid_samples();
    test_pose_capture();
#endif
    test_frames();
    test_tracks();
    test_key_renderers();
    test_poses();
    test_camera();
    test_frame_layers();
    test_baked_frames();
    test_mix();
    test_quaternion_copy();
    test_expand();
    test_uv_duration();
    view_tangent = 1;
    assert(sphere_visible(&center, 1, 5));
    assert(!sphere_visible(&center, 1, 4));
    assert(!sphere_visible(&center, 0.5F, 5));
#ifdef NONMATCHING
    test_joint_draw();
#if SHINE_SCENERY
    test_short_chain();
#endif
    batches = 0;
#endif
    test_visible_trees();
    return 0;
}
