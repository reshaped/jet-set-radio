/* draw_easy_mesh_offset draws mesh in two passes, and puts its lists back
 * after each. the first, with no polygon list, only projects the vertices.
 * the second, with no vertex list, draws the polygons from those projections.
 * between them, each vertex of the first vertex chunk moves by x and y on the
 * screen. the reciprocal of its inverse_z drops by z. the original's loop
 * steps a vertex before it tests the count, so the chunk must hold one. the
 * port draws nothing for an empty chunk */
#include "motion/projected.h"
#include "draw/matrix.h"

void draw_easy_model_offset(Model *model, float x, float y, float z)
{
    while (model) {
        njPushMatrix(0);
        njTranslateEx(&model->position);
        njRotateEx(&model->rotation, 0);
        njScaleEx(&model->scale);
        if (model->mesh) {
            draw_easy_mesh_offset(model->mesh, x, y, z);
        }
        if (model->child) {
            draw_easy_model_offset(model->child, x, y, z);
        }
        njPopMatrix(1);
        model = model->sibling;
    }
}

void draw_easy_mesh_offset(Mesh *mesh, float x, float y, float z)
{
    EasyVertex *vertex = PROJECTED_VERTICES;
    void *polygons;
    int count = projected_count(mesh);
    int *vertices;
#ifdef NONMATCHING
    if (!count) {
        return;
    }
#endif
    polygons = mesh->polygons;
    mesh->polygons = 0;
    njCnkEasyDrawModel(mesh);
    do {
        vertex->x += x;
        vertex->y += y;
        vertex->inverse_z = offset_depth(vertex->inverse_z, z);
        ++vertex;
    } while (--count);
    mesh->polygons = polygons;
    vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkEasyDrawModel(mesh);
    mesh->vertices = vertices;
}
