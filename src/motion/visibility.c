#include "draw/matrix.h"
#include "motion/math.h"
#include "motion/mesh.h"
#ifdef NONMATCHING
#include "scenery.h"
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
    if (game_sqrt(p.x * p.x + p.y * p.y) > z * view_tangent + radius) {
        return 0;
    }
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
/* the port draws a whole tree between one njGetkmPointer and njSetkmPointer.
 * Ninja's object draws do the same. both make the first call at the first
 * visible mesh. the original's njCnkEasyDrawModel and njCnkSimpleDrawModel make
 * the pair of calls around each mesh */

enum TreeMode { TREE_EASY, TREE_SIMPLE, TREE_SCALED, TREE_OBJECT };

static int draw_tree(Model *model, float distance, enum TreeMode mode,
                     int got_pointer)
{
    for (; model; model = model->sibling) {
        int order = mode == TREE_OBJECT ? model->flags & NJD_EVAL_ZXY_ANG : 0;
        int pushed = push_model_transform(model, order);
        Mesh *mesh = model->mesh;
        if (mesh && !(model->flags & MODEL_HIDE)) {
            float radius = mode == TREE_SCALED ? transform_radius(mesh->radius)
                                               : mesh->radius;
            int simple = mode == TREE_SIMPLE;
            int visible = mode == TREE_OBJECT ||
                          sphere_visible(&mesh->center, radius, distance);
            if (visible) {
                if (!got_pointer) {
                    njGetkmPointer();
                    got_pointer = 1;
                }
                if (mesh->polygons &&
                    !scenery_visible(mesh->vertices, simple)) {
                    scenery_materials(mesh->polygons, simple);
                } else if (simple) {
                    _njCnkSimpleDrawModel(mesh);
                } else {
                    _njCnkEasyDrawModel(mesh);
                }
            }
        }
        if (model->child && !(model->flags & MODEL_SKIP_CHILDREN)) {
            /* only a scaled tree's top joints, model and its siblings, have
             * their radii scaled. their children test radii as stored, as the
             * original's do */
            got_pointer =
                draw_tree(model->child, distance,
                          mode == TREE_SCALED ? TREE_EASY : mode, got_pointer);
        }
        if (pushed) {
            njPopMatrixEx();
        }
    }
    return got_pointer;
}

static void draw_scenery(Model *model, float distance, enum TreeMode mode)
{
    if (draw_tree(model, distance, mode, 0)) {
        njSetkmPointer();
    }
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
