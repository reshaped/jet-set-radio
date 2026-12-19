#if defined(DREAMCAST) && SHINE_SCENERY
#include <stdint.h>
#include <string.h>
#include <dc/render.h>
#include <sh4zam/shz_scalar.h>
#include "motion/blend.h"
#include "motion/math.h"
#include "stages/models.h"
#include "stages/spawn_task.h"
#include "shine_stage.h"
#include "traffic.h"
#ifdef __sh__
_Bool scene_wall_hides_box(const float low[3], const float high[3]);
#endif

/* Shibuya traffic cars: root shadow, fixed chassis, front steering, rear axle.
 */
enum {
    FIRST_ROUTE = 6,
    ROUTES = 2,
    CARS = 9,
    WHEELS = 3,
    JOINTS = 2 + WHEELS,
    ROUTE_FRAMES = 1200,
    KEY_STEP = 8
};
enum { ROAD_POSITION, ROAD_ROTATION, STEERING, ROLL, CHANNELS };

typedef struct {
    KeyMotion *motion;
    RotationTrack *tracks;
    unsigned frames;
    unsigned short keys[ROUTE_FRAMES / KEY_STEP][CHANNELS];
} Route;

typedef struct {
    Model *models[CARS];
    float low[CARS][3];
    float high[CARS][3];
    unsigned shared;
    unsigned bounded;
} Fleet;

static Route routes[ROUTES];
static Fleet near_cars, far_cars;

/* The motion keys extend past the start of the zone texture buffer. */
static int resident(const void *p, unsigned bytes)
{
    return !((uintptr_t)p & 3) &&
           (uintptr_t)p - (uintptr_t)stage_buffer <=
               MISSION_DATA_BUFFER - STAGE_BUFFER_ADDRESS - bytes;
}

/* The model lists precede the zone textures. Even a full 16-bit chunk
 * length stays in the archive's address range from here. */
static int geometry(const void *p)
{
    return !((uintptr_t)p & 3) &&
           (uintptr_t)p - (uintptr_t)stage_buffer <
               ZONE_TEXTURE_BUFFER - STAGE_BUFFER_ADDRESS;
}

/* Each entry names the first possible upper key in an eight-frame interval.
 * The four channels have different key spacings. */
static int index_track(Route *route, unsigned channel, const void *keys,
                       unsigned count, unsigned frames)
{
    const unsigned stride = sizeof(RotationKey);
    _Static_assert(sizeof(VectorKey) == sizeof(RotationKey), "key stride");
    if (!count || count > frames || !resident(keys, count * stride) ||
        key_frame(keys, stride, 0) ||
        key_frame(keys, stride, count - 1) != frames - 1) {
        return 0;
    }
    unsigned t = 0, previous = 0;
    for (unsigned i = 0; i < count; ++i) {
        unsigned at = key_frame(keys, stride, i);
        if ((i && at <= previous) || at >= frames) {
            return 0;
        }
        while (t <= at) {
            route->keys[t / KEY_STEP][channel] = i;
            t += KEY_STEP;
        }
        previous = at;
    }
    return 1;
}

static void bind_route(Route *route, KeyMotion *motion)
{
    if (!resident(motion, sizeof *motion) ||
        motion->channels != (CHANNEL_POSITION | CHANNEL_ROTATION) ||
        (motion->interpolation & KEY_INTERPOLATION_MASK) ||
        motion->frames < 2 || motion->frames > ROUTE_FRAMES ||
        !resident(motion->tracks, JOINTS * sizeof(RotationTrack))) {
        return;
    }
    RotationTrack *t = motion->tracks;
    unsigned n = motion->frames;
    unsigned front = t[2].rotation_count;
    if (t[1].position_count || t[1].rotation_count || t[2].position_count ||
        t[3].position_count || t[4].position_count ||
        front != t[3].rotation_count ||
        !index_track(route, ROAD_POSITION, t[0].positions, t[0].position_count,
                     n) ||
        !index_track(route, ROAD_ROTATION, t[0].rotations, t[0].rotation_count,
                     n) ||
        !index_track(route, STEERING, t[2].rotations, front, n) ||
        !index_track(route, ROLL, t[4].rotations, t[4].rotation_count, n) ||
        !resident(t[3].rotations, front * sizeof(RotationKey)) ||
        memcmp(t[2].rotations, t[3].rotations, front * sizeof(RotationKey))) {
        return;
    }
    route->motion = motion;
    route->tracks = t;
    route->frames = n;
}

static int part_data(const Mesh *mesh)
{
    return resident(mesh, sizeof *mesh) && geometry(mesh->vertices) &&
           geometry(mesh->polygons);
}

static Model *bind_car(Model *model)
{
    if (!resident(model, sizeof *model) || model->sibling || !model->mesh ||
        !(model->flags & MODEL_UNIT_SCALE)) {
        return NULL;
    }
    Model *body = model->child;
    unsigned unit =
        MODEL_UNIT_POSITION | MODEL_UNIT_ROTATION | MODEL_UNIT_SCALE;
    if (!resident(body, sizeof *body) || body->child || !body->mesh ||
        (body->flags & unit) != unit) {
        return NULL;
    }
    Model *wheel = body->sibling;
    for (unsigned i = 0; i < WHEELS; ++i, wheel = wheel->sibling) {
        if (!resident(wheel, sizeof *wheel) || wheel->child ||
            (wheel->flags & MODEL_UNIT_POSITION) || !part_data(wheel->mesh) ||
            !traffic_part_match(wheel->mesh, body->sibling->mesh, 0)) {
            return NULL;
        }
    }
    return wheel ? NULL : model;
}

#ifdef __sh__
static void expand_car_sphere(float low[3], float high[3], const Vec3 *center,
                              float radius)
{
    const float c[3] = {center->x, center->y, center->z};
    for (unsigned k = 0; k < 3; ++k) {
        if (c[k] - radius < low[k]) {
            low[k] = c[k] - radius;
        }
        if (c[k] + radius > high[k]) {
            high[k] = c[k] + radius;
        }
    }
}

static int compute_car_bounds(const Model *model, float low[3], float high[3])
{
    const Mesh *shadow = model->mesh;
    const Model *body = model->child;
    const Mesh *chassis = body->mesh;
    if (!(shadow->radius > 0.0F) || !(chassis->radius > 0.0F)) {
        return 0;
    }
    low[0] = shadow->center.x - shadow->radius;
    low[1] = shadow->center.y - shadow->radius;
    low[2] = shadow->center.z - shadow->radius;
    high[0] = shadow->center.x + shadow->radius;
    high[1] = shadow->center.y + shadow->radius;
    high[2] = shadow->center.z + shadow->radius;
    expand_car_sphere(low, high, &chassis->center, chassis->radius);

    const Model *wheel = body->sibling;
    for (unsigned i = 0; i < WHEELS; ++i, wheel = wheel->sibling) {
        const Mesh *wm = wheel->mesh;
        if (!(wm->radius > 0.0F)) {
            return 0;
        }
        float s = 1.0F;
        if (!(wheel->flags & MODEL_UNIT_SCALE)) {
            float sx = wheel->scale.x < 0.0F ? -wheel->scale.x : wheel->scale.x;
            float sy = wheel->scale.y < 0.0F ? -wheel->scale.y : wheel->scale.y;
            float sz = wheel->scale.z < 0.0F ? -wheel->scale.z : wheel->scale.z;
            s = sx > sy ? sx : sy;
            if (sz > s) {
                s = sz;
            }
        }
        float cx = wm->center.x, cy = wm->center.y, cz = wm->center.z;
        float offset = shz_sqrtf_fsrra(cx * cx + cy * cy + cz * cz);
        expand_car_sphere(low, high, &wheel->position,
                          s * (offset + wm->radius));
    }
    return 1;
}
#endif

/* Most chassis use the wheels' texture. A second material or a separate
 * strip list keeps the chassis on the general path. */
static void bind_fleet(Fleet *fleet, Model **models, int force_alpha)
{
    fleet->shared = 0;
    fleet->bounded = 0;
    for (unsigned i = 0; i < CARS; ++i) {
        Model *model = bind_car(models[i]);
        fleet->models[i] = model;
        if (model && part_data(model->child->mesh)) {
            if (traffic_part_match(model->child->mesh,
                                   model->child->sibling->mesh, force_alpha)) {
                fleet->shared |= 1U << i;
            }
#ifdef __sh__
            if (part_data(model->mesh) &&
                compute_car_bounds(model, fleet->low[i], fleet->high[i])) {
                fleet->bounded |= 1U << i;
            }
#endif
        }
    }
}

void reset_traffic(void)
{
    for (unsigned i = 0; i < ROUTES; ++i) {
        routes[i].motion = NULL;
    }
}

void bind_traffic(void)
{
    reset_traffic();
    for (unsigned i = 0; i < ROUTES; ++i) {
        bind_route(routes + i, stage1_group6_motions[FIRST_ROUTE + i]);
    }
    bind_fleet(&near_cars, stage1_group6_models, 1);
    bind_fleet(&far_cars, stage1_group6_alt_models, 0);
}

static inline void traffic_angle(Angles *out, RotationKey *to, unsigned next,
                                 float frame)
{
    while (to->frame < next) {
        ++to;
    }
    RotationKey *from = to - 1;
    float weight = (frame - from->frame) / (to->frame - from->frame);
    blend_angles(out, &from->value, &to->value, weight);
}

void draw_spawn_motion(const SpawnTask *child)
{
    Model *model = child->model;
    KeyMotion *motion = child->motion;
    if (!model || !motion) {
        return;
    }
    const float *phase =
        child->sample.half ? &child->sample.frame : &child->frame;
    float frame = *phase;
    bool phase_valid =
        finite_float_at(phase) && frame >= 0.0F && frame < motion->frames;
    /* Changing the evaluator must not change a valid midpoint sample.
     * Keep malformed phases out of the generic key search as well. */
    if (!phase_valid) {
        if (!finite_float_at(&child->frame) || child->frame < 0.0F ||
            child->frame >= motion->frames) {
            return;
        }
        frame = child->frame;
    }
    unsigned index = child->index;
    const Fleet *fleet = model == child->near_model ? &near_cars : &far_cars;
    const Route *route = motion == routes[0].motion ? routes : routes + 1;
    if (route->motion != motion || route->tracks != motion->tracks ||
        route->frames != motion->frames || index >= CARS ||
        model != fleet->models[index] || child->pulse ||
        shine_active_stage() != 0 || !phase_valid ||
        frame >= motion->frames - 1) {
        draw_key_motion(model, motion, frame);
        return;
    }
    unsigned next = (unsigned)frame + 1;
    const unsigned short *k = route->keys[next / KEY_STEP];
    RotationTrack *tracks = motion->tracks;
    VectorKey *to = tracks->positions + k[ROAD_POSITION];
    while (to->frame < next) {
        ++to;
    }
    VectorKey *from = to - 1;
    float weight = (frame - from->frame) / (to->frame - from->frame);
    Vec3 position;
    interpolate_vector(&position, &from->value, &to->value, weight);
    Angles rotation, front, rear;
    traffic_angle(&rotation, tracks[0].rotations + k[ROAD_ROTATION], next,
                  frame);

    begin_pose_draw(MESH_TOON);
    if (!njPushMatrixEx()) {
        end_pose_draw(MESH_TOON);
        return;
    }
    njTranslateEx(&position);
    njRotateEx(&rotation, 0);
#ifdef __sh__
    if ((fleet->bounded & (1U << index)) &&
        scene_wall_hides_box(fleet->low[index], fleet->high[index])) {
        njPopMatrixEx();
        end_pose_draw(MESH_TOON);
        return;
    }
#endif
    traffic_angle(&front, tracks[2].rotations + k[STEERING], next, frame);
    traffic_angle(&rear, tracks[4].rotations + k[ROLL], next, frame);
    Model *body = model->child;
    draw_key_mesh(model->mesh);
    int reuse = 0;
    if (fleet->shared & (1U << index)) {
        reuse = traffic_part_draw(body->mesh, 0);
    } else {
        draw_key_mesh(body->mesh);
    }
    Model *wheel = body->sibling;
    for (unsigned i = 0; i < WHEELS; ++i, wheel = wheel->sibling) {
        if (!njPushMatrixEx()) {
            break;
        }
        njTranslateEx(&wheel->position);
        njRotateEx(i == WHEELS - 1 ? &rear : &front, 0);
        if (!(wheel->flags & MODEL_UNIT_SCALE)) {
            njScaleEx(&wheel->scale);
        }
        reuse = traffic_part_draw(wheel->mesh, reuse);
        njPopMatrixEx();
    }
    njPopMatrixEx();
    end_pose_draw(MESH_TOON);
}
#endif
