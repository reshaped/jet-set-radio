/* a host test of the PREPARE that PROP_SOURCE defines. each stub checks
 * step, its call's place in PREPARE's order */
#include <assert.h>
#include PROP_SOURCE

/* the bounce prop has twice the draw radius and registers both sphere bits */
#ifdef JGR_BOUNCE_PROP_H
enum { EXPECTED_SPHERE_MASK = 3, EXPECTED_DRAW_DISTANCE_SQ = 10000 };
#else
enum { EXPECTED_SPHERE_MASK = 1, EXPECTED_DRAW_DISTANCE_SQ = 2500 };
#endif

static ActiveProp prop;
static Model models[2];
static TextureList textures[2];
static Hit old_hit, new_hit;
static int step, cameras, draws, bodies;
static float reference_distance, camera;
int queue_busy;

#ifdef TILT_PROP
static CollisionGroup body;
#else
static CollisionBody body;
static Sphere sphere;
static int spheres;
#endif

float camera_distance_squared(Vec3 *position)
{
    assert(!step && position == &prop.position);
    ++cameras;
    return camera;
}

float stage_reference_distance_sq(Vec3 *position)
{
    assert(!step && position == &prop.position);
    step = 1;
    return reference_distance;
}

int njPushMatrixEx(void)
{
    assert(step == 1);
    step = 2;
    return 1;
}

void translate(float x, float y, float z)
{
    assert(step == 2 && x == 2 && y == 3 && z == -4);
    step = 3;
}

void njRotateXYZ(float (*m)[16], int x, int y, int z)
{
    assert(step == 3 && !m && x == 170 && y == -240 && z == 395);
#ifdef TILT_PROP
    step = 5;
#else
    step = 4;
#endif
}

void scale_matrix(float x, float y, float z)
{
    assert(step == 4 && x == 0.5F && y == 1 && z == -1);
    step = 5;
}

#ifdef NONMATCHING
void njGetMatrix(NJS_MATRIX *m)
#else
void njGetMatrix(float m[4][4])
#endif
{
    assert(step == 5 && m == MATRIX_ARG(prop.task.matrix) &&
           (prop.task.flags & TASK_MATRIX));
    prop.task.matrix[0][0] = 17;
    step = 6;
}

int njPopMatrixEx(void)
{
    assert(step == 6);
    step = 7;
    return 1;
}

#ifdef REUSE_PLACEMENT
/* Placed bodies register outside the matrix push. The cached path skips
 * that push entirely. */
static int registration_step = 7;
#else
enum { registration_step = 6 };
#endif

#ifdef TILT_PROP
void register_collision_track(CollisionGroup *group, KeyMotion *track,
                              float frame, Hit **hits, int id, Vec3 *points)
{
    assert(group == &body && !track && !frame && !points);
#else
void register_sphere(Sphere *object, BoundingSphere *box, Hit **hits, int id,
                     int mask)
{
    assert(step == registration_step && object == &sphere && id == 42 &&
           box == &prop.bounds);
    assert(box->center.x == 2 && box->center.y == 3 && box->center.z == -4);
    assert(box->radius == 7 && hits == &prop.contacts);
    assert(mask == EXPECTED_SPHERE_MASK);
    *hits = &new_hit;
    ++spheres;
}

void register_body(CollisionBody *object, Hit **hits, int id)
{
    assert(object == &body);
#endif
    assert(step == registration_step && hits == &prop.hits && id == 42);
    *hits = &new_hit;
    ++bodies;
}

void CALLBACK(draw)(PropCommandData *cmd)
{
    (void)cmd;
}
void CALLBACK(init)(ActiveProp *p, PropCommandData *cmd)
{
    (void)p;
    (void)cmd;
}
void CALLBACK(destroy)(PropCommandData *cmd)
{
    (void)cmd;
}

Command *create_command(Task *task, CommandCallback execute, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    assert(step == (registration_step == 1 ? 1 : 7) && task == &prop.task &&
           size == sizeof(PropCommandData));
    assert(execute == (CommandCallback)CALLBACK(draw));
    assert(init == (CommandInit)CALLBACK(init));
    assert(destroy == (CommandCallback)CALLBACK(destroy));
    ++draws;
    return 0;
}

/* run PREPARE with distance as the prop's squared distance from the stage's
 * reference. check that it draws only when visible, stores the matrix and
 * keeps the task's other flags */
static void prepare(float distance, int visible)
{
    reference_distance = distance;
    step = bodies = draws = cameras = 0;
    prop.task.flags = 0x80;
    prop.task.matrix[0][0] = 0;
    PREPARE(&prop);
    assert(step == 7 && draws == visible);
    assert(prop.task.flags == (0x80 | TASK_MATRIX) &&
           prop.task.matrix[0][0] == 17);
}

int main(void)
{
    prop.task.id = 42;
    prop.position = (Vec3){2, 3, -4};
    prop.rotation = (Angles){170, -240, 395};
    prop.model = &models[0];
    prop.textures = &textures[0];
#ifndef TILT_PROP
    prop.scale = (Vec3){0.5F, 1, -1};
    prop.contacts = &old_hit;
#endif
    prop.hits = &old_hit;
    /* with no body, an idle prop leaves its hits and clears its contacts */
    prepare(0, 1);
    assert(!bodies && !cameras && prop.hits == &old_hit);
    assert(prop.model == &models[0] && prop.textures == &textures[0]);
#ifndef TILT_PROP
    assert(!prop.contacts);
#endif
#ifndef SINGLE_MODEL
    /* the far model and textures take over once the camera's squared
     * distance reaches lod_distance_squared */
    prop.lod_distance_squared = 100;
    prop.near_model = &models[0];
    prop.far_model = &models[1];
    prop.near_textures = &textures[0];
    prop.far_textures = &textures[1];
    camera = 100;
    prepare(0, 1);
    assert(cameras == 1 && prop.model == &models[1] &&
           prop.textures == &textures[1]);
    camera = 99;
#endif
    /* an idle prop registers its body inside a squared distance of 900.
     * outside it, the prop clears its hits. a Stage2Bounce prop ignores the
     * distance, and registers its body whenever the queue isn't busy */
    prop.body = &body;
    prepare(899, 1);
    assert(bodies == 1 && prop.hits == &new_hit);
    assert(prop.model == &models[0] && prop.textures == &textures[0]);
#ifdef REUSE_PLACEMENT
    /* update_tasks clears TASK_MATRIX each tick. The prop must restore it
     * for replay commands, even as the camera switches to the far model. */
    prop.task.flags = TASK_AT_REST;
    prop.task.matrix[0][0] = 23;
    registration_step = 1;
    step = bodies = draws = cameras = 0;
    camera = 101;
    PREPARE(&prop);
    assert(step == 1 && bodies == 1 && draws == 1 && cameras == 1);
    assert(prop.task.flags == (TASK_AT_REST | TASK_MATRIX));
    assert(prop.task.matrix[0][0] == 23);
    assert(prop.model == &models[1] && prop.textures == &textures[1]);
    registration_step = 7;
#endif
    prepare(900, 1);
#ifdef JGR_STAGE2_BOUNCE_H
    assert(bodies == 1 && prop.hits == &new_hit);
    queue_busy = 1;
    prepare(0, 1);
#endif
    assert(!bodies && !prop.hits);
    prepare(EXPECTED_DRAW_DISTANCE_SQ - 1, 1);
    prepare(EXPECTED_DRAW_DISTANCE_SQ, 0);
#ifndef TILT_PROP
    /* airborne, the prop sweeps its sphere for contacts at any distance, and
     * its hits clear. falling, it registers neither */
    prop.state = BOUNCE_AIRBORNE;
    prop.hits = &old_hit;
    prop.contacts = &old_hit;
    prop.bounds.radius = 7;
    prepare(0, 1);
    assert(!bodies && !spheres && !prop.hits && prop.contacts == &old_hit);
    prop.sphere = &sphere;
    prepare(15000, 0);
    assert(!bodies && spheres == 1 && prop.contacts == &new_hit);
    prop.state = BOUNCE_FALL;
    prop.hits = &old_hit;
    prepare(0, 1);
    assert(!bodies && spheres == 1 && prop.hits == &old_hit &&
           prop.contacts == &new_hit);
#endif
    return 0;
}
