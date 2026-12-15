#include "collision/model.h"

void bound_moving_geometry(Bounds *box, MovingGeometry *geometry)
{
    Vec3 *vertices;
    Face *face;
    unsigned count, i, j;
    Bounds bounds;
    int index;

    if (geometry->current_vertex_buffer) {
        vertices = geometry->vertices[1];
    } else {
        vertices = geometry->vertices[0];
    }
    face = geometry->faces;
    for (i = 0; i < geometry->face_count; ++face, ++i) {
        count = (face->flags & STRIP_TRIANGLE_COUNT) + 2;
        index = face->indices[0];
        bounds.min = *vec_at(vertices, index);
        index = face->indices[0];
        bounds.max = *vec_at(vertices, index);
        for (j = 1; j < count; ++j) {
            expand_bounds(vec_at(vertices, face->indices[j]), &bounds);
        }
        face->bounds = bounds;
        expand_bounds(&bounds.min, box);
        expand_bounds(&bounds.max, box);
    }
}

void expand_bounds(Vec3 *point, Bounds *bounds)
{
    if (bounds->min.x > point->x) {
        bounds->min.x = point->x;
    }
    if (bounds->min.y > point->y) {
        bounds->min.y = point->y;
    }
    if (bounds->min.z > point->z) {
        bounds->min.z = point->z;
    }
    if (point->x > bounds->max.x) {
        bounds->max.x = point->x;
    }
    if (point->y > bounds->max.y) {
        bounds->max.y = point->y;
    }
    if (point->z > bounds->max.z) {
        bounds->max.z = point->z;
    }
}

void free_collision_group(CollisionGroup *group)
{
    syFree(group);
}
