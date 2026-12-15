/* the mesh draws of MESH_EASY_OFFSET and MESH_SIMPLE_OFFSET. each moves a
 * mesh's projected vertices by motion_offset, between Ninja's projection and
 * its polygons */
#include "motion/projected.h"

void draw_easy_offset(Mesh *mesh)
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
        vertex->x += motion_offset.x;
        vertex->y += motion_offset.y;
        vertex->inverse_z = offset_depth(vertex->inverse_z, motion_offset.z);
        ++vertex;
    } while (--count);
    mesh->polygons = polygons;
    vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkEasyDrawModel(mesh);
    mesh->vertices = vertices;
}

void draw_simple_offset(Mesh *mesh)
{
    SimpleVertex *vertex = PROJECTED_VERTICES;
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
    njCnkSimpleDrawModel(mesh);
    do {
        vertex->x += motion_offset.x;
        vertex->y += motion_offset.y;
        vertex->inverse_z = offset_depth(vertex->inverse_z, motion_offset.z);
        ++vertex;
    } while (--count);
    mesh->polygons = polygons;
    vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkSimpleDrawModel(mesh);
    mesh->vertices = vertices;
}
