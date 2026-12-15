#include "motion/model_depth.h"
#include "draw/render.h"
#include "draw/matrix.h"
#include "motion/projected.h"

/* njDrawPolygon's trans argument for a translucent polygon */
#define POLYGON_TRANSLUCENT 1

void draw_screen_bounds(ScreenBounds *bounds, float depth, unsigned color)
{
    PolygonVertex vertices[4];
#ifdef NONMATCHING
    if (!bounds || !depth) {
        return;
    }
#endif
    vertices[0].x = bounds->left;
    vertices[0].y = bounds->top;
    vertices[0].z = -1.0F / depth;
    vertices[0].col = color;
    vertices[1].x = bounds->left;
    vertices[1].y = bounds->bottom;
    vertices[1].z = -1.0F / depth;
    vertices[1].col = color;
    vertices[2].x = bounds->right;
    vertices[2].y = bounds->top;
    vertices[2].z = -1.0F / depth;
    vertices[2].col = color;
    vertices[3].x = bounds->right;
    vertices[3].y = bounds->bottom;
    vertices[3].z = -1.0F / depth;
    vertices[3].col = color;
    njDrawPolygon(vertices, 4, POLYGON_TRANSLUCENT);
}

int simple_depth_count;
int *simple_depth_vertices;
void *simple_depth_polygons;
int easy_depth_count;
int *easy_depth_vertices;
void *easy_depth_polygons;

/* push the matrix and apply model's bind transform, ignoring its unit flags. it
 * sets buffer to the projected vertices */
#define PUSH_DEPTH_TRANSFORM(model, buffer)                                    \
    do {                                                                       \
        float x, y, z, sx, sy, sz;                                             \
        int ax, ay, az;                                                        \
        njPushMatrix(0);                                                       \
        x = (model)->position.x;                                               \
        y = (model)->position.y;                                               \
        z = (model)->position.z;                                               \
        sx = (model)->scale.x;                                                 \
        sy = (model)->scale.y;                                                 \
        sz = (model)->scale.z;                                                 \
        ax = (model)->rotation.x;                                              \
        ay = (model)->rotation.y;                                              \
        az = (model)->rotation.z;                                              \
        (buffer) = PROJECTED_VERTICES;                                         \
        njTranslate(0, x, y, z);                                               \
        njRotateZXY(0, ax, ay, az);                                            \
        njScale(0, sx, sy, sz);                                                \
    } while (0)

/* draw mesh in two passes: Ninja projects its vertices, then sends its polygons
 * from them. between the two, each of the count vertices at vertex has its
 * inverse_z divided by depth */
void draw_easy_mesh_depth(Mesh *mesh, EasyVertex *vertex, int count,
                          float depth)
{
#ifdef NONMATCHING
    if (!mesh || !vertex || !depth || count <= 0 || count > _nj_vertex_num_) {
        return;
    }
#endif
    easy_depth_polygons = mesh->polygons;
    mesh->polygons = 0;
    njCnkEasyDrawModel(mesh);
    do {
        vertex->inverse_z /= depth;
        ++vertex;
    } while (--count);
    mesh->polygons = easy_depth_polygons;
    easy_depth_vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkEasyDrawModel(mesh);
    mesh->vertices = easy_depth_vertices;
}

void draw_easy_model_depth(Model *model, float depth)
{
    EasyVertex *buffer;
#ifdef NONMATCHING
    if (!model || !depth) {
        return;
    }
#endif
    PUSH_DEPTH_TRANSFORM(model, buffer);
    if (model->mesh) {
        easy_depth_count = projected_count(model->mesh);
        draw_easy_mesh_depth(model->mesh, buffer, easy_depth_count, -depth);
    }
    if (model->child) {
        draw_easy_model_depth(model->child, depth);
    }
    njPopMatrix(1);
    if (model->sibling) {
        draw_easy_model_depth(model->sibling, depth);
    }
}

void draw_simple_mesh_depth(Mesh *mesh, SimpleVertex *vertex, int count,
                            float depth)
{
#ifdef NONMATCHING
    if (!mesh || !vertex || !depth || count <= 0 || count > _nj_vertex_num_) {
        return;
    }
#endif
    simple_depth_polygons = mesh->polygons;
    mesh->polygons = 0;
    njCnkSimpleDrawModel(mesh);
    do {
        vertex->inverse_z /= depth;
        ++vertex;
    } while (--count);
    mesh->polygons = simple_depth_polygons;
    simple_depth_vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkSimpleDrawModel(mesh);
    mesh->vertices = simple_depth_vertices;
}

void draw_simple_model_depth(Model *model, float depth)
{
    SimpleVertex *buffer;
#ifdef NONMATCHING
    if (!model || !depth) {
        return;
    }
#endif
    PUSH_DEPTH_TRANSFORM(model, buffer);
    if (model->mesh) {
        simple_depth_count = projected_count(model->mesh);
        draw_simple_mesh_depth(model->mesh, buffer, simple_depth_count, -depth);
    }
    if (model->child) {
        draw_simple_model_depth(model->child, depth);
    }
    njPopMatrix(1);
    if (model->sibling) {
        draw_simple_model_depth(model->sibling, depth);
    }
}
