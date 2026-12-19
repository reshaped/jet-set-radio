/* each draws mesh in two passes, and puts its lists back after each. the
 * first, with no polygon list, only projects the vertices into
 * PROJECTED_VERTICES. the second, with no vertex list, draws the polygons from
 * those projections. between them, inverse_z becomes -inverse_z / depth for
 * each vertex of the first vertex chunk. the original's loop steps a vertex
 * before it tests the count, so the chunk must hold one. the port draws
 * nothing for an empty chunk or a depth of 0 */
#include "motion/projected.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include <dc/render.h>
#endif

void draw_easy_depth(Mesh *mesh, float depth)
{
    EasyVertex *vertex = PROJECTED_VERTICES;
    void *polygons;
    int count = projected_count(mesh);
    int *vertices;
#ifdef NONMATCHING
    if (!count || !depth) {
        return;
    }
#endif
#if defined(DREAMCAST) && SHINE_SCENERY
    if (draw_depth_joint(mesh, depth, 0)) {
        return;
    }
#endif
    polygons = mesh->polygons;
    mesh->polygons = 0;
    njCnkEasyDrawModel(mesh);
    do {
        vertex->inverse_z = -vertex->inverse_z / depth;
        ++vertex;
    } while (--count);
    mesh->polygons = polygons;
    vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkEasyDrawModel(mesh);
    mesh->vertices = vertices;
}

void draw_simple_depth(Mesh *mesh, float depth)
{
    SimpleVertex *vertex = PROJECTED_VERTICES;
    void *polygons;
    int count = projected_count(mesh);
    int *vertices;
#ifdef NONMATCHING
    if (!count || !depth) {
        return;
    }
#endif
#if defined(DREAMCAST) && SHINE_SCENERY
    if (draw_depth_joint(mesh, depth, 1)) {
        return;
    }
#endif
    polygons = mesh->polygons;
    mesh->polygons = 0;
    njCnkSimpleDrawModel(mesh);
    do {
        vertex->inverse_z = -vertex->inverse_z / depth;
        ++vertex;
    } while (--count);
    mesh->polygons = polygons;
    vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkSimpleDrawModel(mesh);
    mesh->vertices = vertices;
}

void draw_full_depth(Mesh *mesh, float depth)
{
    FullVertex *vertex = PROJECTED_VERTICES;
    void *polygons;
    int count = projected_count(mesh);
    int *vertices;
#ifdef NONMATCHING
    if (!count || !depth) {
        return;
    }
#endif
    polygons = mesh->polygons;
    mesh->polygons = 0;
    njCnkDrawModel(mesh);
    do {
        vertex->inverse_z = -vertex->inverse_z / depth;
        ++vertex;
    } while (--count);
    mesh->polygons = polygons;
    vertices = mesh->vertices;
    mesh->vertices = 0;
    njCnkDrawModel(mesh);
    mesh->vertices = vertices;
}

void draw_toon_depth(Mesh *mesh, float depth)
{
    SimpleVertex *vertex = PROJECTED_VERTICES;
    void *polygons;
    int count = projected_count(mesh);
    int *vertices;
#ifdef NONMATCHING
    if (!count || !depth) {
        return;
    }
#endif
    polygons = mesh->polygons;
    mesh->polygons = 0;
    draw_toon_model(mesh);
    do {
        vertex->inverse_z = -vertex->inverse_z / depth;
        ++vertex;
    } while (--count);
    mesh->polygons = polygons;
    vertices = mesh->vertices;
    mesh->vertices = 0;
    draw_toon_model(mesh);
    mesh->vertices = vertices;
}
