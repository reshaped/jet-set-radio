#include "draw/matrix.h"
#include "motion/math.h"
#include "motion/mesh.h"
#ifdef NONMATCHING
#ifdef DREAMCAST
#include <dc/timing.h>
#if defined(__sh__) && SHINE_SCENERY
_Bool scene_wall_hides_sphere(float cx, float cy, float cz, float radius);
#endif
#endif
#endif

int sphere_visible(Vec3 *center, float radius, float distance)
{
    Vec3 p;
    float z;
    transform_point(center, &p);
    z = p.z;
    if (z > distance) {
        return 0;
    }
    z += radius;
    if (z < 0) {
        return 0;
    }
#ifdef NONMATCHING
    {
        float limit = z * view_tangent + radius;
        if (limit < 0.0F || p.x * p.x + p.y * p.y > limit * limit) {
            return 0;
        }
    }
#if defined(DREAMCAST) && defined(__sh__) && SHINE_SCENERY
    if (scene_wall_hides_sphere(center->x, center->y, center->z, radius)) {
        return 0;
    }
#endif
#else
    if (game_sqrt(p.x * p.x + p.y * p.y) > z * view_tangent + radius) {
        return 0;
    }
#endif
    return 1;
}

int origin_visible(float radius, float distance)
{
    Vec3 origin = {0, 0, 0};
    return sphere_visible(&origin, radius, distance);
}

static inline int push_model_transform(Model *model, int order)
{
#ifdef NONMATCHING
    /* where all three unit flags are set, the port pushes no matrix and returns
     * 0. the original pushes one at every joint */
    const unsigned unit_flags =
        MODEL_UNIT_POSITION | MODEL_UNIT_ROTATION | MODEL_UNIT_SCALE;
    if ((model->flags & unit_flags) == unit_flags) {
        return 0;
    }
#endif
    njPushMatrixEx();
    if (!(model->flags & MODEL_UNIT_POSITION)) {
        njTranslateEx(&model->position);
    }
    if (!(model->flags & MODEL_UNIT_ROTATION)) {
        njRotateEx(&model->rotation, order);
    }
    if (!(model->flags & MODEL_UNIT_SCALE)) {
        njScaleEx(&model->scale);
    }
    return 1;
}

#ifdef NONMATCHING
enum TreeMode { TREE_EASY, TREE_SIMPLE, TREE_SCALED, TREE_OBJECT };

/* Return Ninja's clip result for the object traversal below. */
static inline int draw_mesh(Mesh *mesh, float distance, enum TreeMode mode,
                            int *got_pointer)
{
    if (mode != TREE_OBJECT) {
        float radius =
            mode == TREE_SCALED ? transform_radius(mesh->radius) : mesh->radius;
        if (!sphere_visible(&mesh->center, radius, distance)) {
            return 0;
        }
    }
#if defined(DREAMCAST) && SHINE_SCENERY
    /* The same list can continue across independent scenery trees. */
    (void)got_pointer;
#else
    if (!*got_pointer) {
        njGetkmPointer();
        *got_pointer = 1;
    }
#endif
    if (mode == TREE_SIMPLE) {
        _njCnkSimpleDrawModel(mesh);
        return 0;
    }
    return _njCnkEasyDrawModel(mesh);
}

/* Ninja opens the list at the first visible mesh and closes it after the
 * last node. */
static void draw_tree(Model *model, float distance, enum TreeMode mode,
                      int *got_pointer)
{
    for (; model; model = model->sibling) {
        int order = mode == TREE_OBJECT ? model->flags & NJD_EVAL_ZXY_ANG : 0;
        int pushed = push_model_transform(model, order);
        int clipped = 0;
        if (model->mesh && !(model->flags & MODEL_HIDE)) {
            clipped = draw_mesh(model->mesh, distance, mode, got_pointer);
        }
        if (model->child && !(model->flags & MODEL_SKIP_CHILDREN) &&
            !(clipped && mode == TREE_OBJECT && pushed &&
              (model->flags & NJD_EVAL_CLIP))) {
            /* only a scaled tree's top joints, model and its siblings, have
             * their radii scaled. their children test radii as stored, as the
             * original's do */
            draw_tree(model->child, distance,
                      mode == TREE_SCALED ? TREE_EASY : mode, got_pointer);
        }
        if (pushed) {
            njPopMatrixEx();
        }
    }
}

static void draw_scenery(Model *model, float distance, enum TreeMode mode)
{
#ifdef DREAMCAST
    TimingPhase previous = timing_begin(TIMING_VISIBILITY);
#endif
    /* Most fixed objects are a single mesh in the placement's frame. */
    const unsigned unit =
        MODEL_UNIT_POSITION | MODEL_UNIT_ROTATION | MODEL_UNIT_SCALE;
    int opened = 0;
    if (model && !model->child && !model->sibling &&
        (model->flags & (unit | MODEL_HIDE)) == unit && model->mesh) {
        draw_mesh(model->mesh, distance, mode, &opened);
    } else {
        draw_tree(model, distance, mode, &opened);
    }
    if (opened) {
        njSetkmPointer();
    }
#ifdef DREAMCAST
    timing_end(previous);
#endif
}

void draw_visible_tree_easy(Model *model, float distance)
{
    draw_scenery(model, distance, TREE_EASY);
}

void draw_visible_tree_simple(Model *model, float distance)
{
    draw_scenery(model, distance, TREE_SIMPLE);
}

void draw_visible_tree_scaled(Model *model, float distance)
{
    draw_scenery(model, distance, TREE_SCALED);
}

/* the original's draw_stage_object is njCnkEasyDrawObject, which tests no
 * sphere */
void draw_stage_object(Model *model)
{
    draw_scenery(model, 0, TREE_OBJECT);
}
#else
void draw_visible_tree_easy(Model *model, float distance)
{
    Mesh *mesh;
    while (model) {
        push_model_transform(model, 0);
        if (!(model->flags & MODEL_HIDE)) {
            mesh = model->mesh;
            if (mesh && sphere_visible(&mesh->center, mesh->radius, distance)) {
                njCnkEasyDrawModel(mesh);
            }
        }
        if (!(model->flags & MODEL_SKIP_CHILDREN)) {
            draw_visible_tree_easy(model->child, distance);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_visible_tree_simple(Model *model, float distance)
{
    Mesh *mesh;
    while (model) {
        push_model_transform(model, 0);
        if (!(model->flags & MODEL_HIDE)) {
            mesh = model->mesh;
            if (mesh && sphere_visible(&mesh->center, mesh->radius, distance)) {
                njCnkSimpleDrawModel(mesh);
            }
        }
        if (!(model->flags & MODEL_SKIP_CHILDREN)) {
            draw_visible_tree_simple(model->child, distance);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}

void draw_visible_tree_scaled(Model *model, float distance)
{
    Mesh *mesh;
    while (model) {
        push_model_transform(model, 0);
        if (!(model->flags & MODEL_HIDE)) {
            mesh = model->mesh;
            if (mesh &&
                sphere_visible(&mesh->center, transform_radius(mesh->radius),
                               distance)) {
                njCnkEasyDrawModel(mesh);
            }
        }
        if (!(model->flags & MODEL_SKIP_CHILDREN)) {
            draw_visible_tree_easy(model->child, distance);
        }
        njPopMatrixEx();
        model = model->sibling;
    }
}
#endif

void draw_visible_easy(Mesh *mesh)
{
    if (mesh && sphere_visible(&mesh->center, mesh->radius, view_distance)) {
        njCnkEasyDrawModel(mesh);
    }
}

void draw_visible_simple(Mesh *mesh)
{
    if (mesh && sphere_visible(&mesh->center, mesh->radius, view_distance)) {
        njCnkSimpleDrawModel(mesh);
    }
}
