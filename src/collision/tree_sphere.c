#include "collision/strip.h"

void sphere_nodes(CollisionNode *node)
{
    while (node) {
        if (node->mask & query_sphere->mask) {
            if (node->type == COLLISION_NODE_GEOMETRY) {
                sphere_geometry(node->child);
            } else if (node->type == COLLISION_NODE_BRANCH) {
                if (bounds_overlap(sphere_bounds, &node->bounds)) {
                    sphere_nodes(node->child);
                }
            } else {
                for (;;) {
                }
            }
        }
        node = node->next;
    }
}

void sphere_group(CollisionGroup *group)
{
    unsigned i;
    if (bounds_overlap(sphere_bounds, &group->bounds)) {
        for (i = 0; i < group->count; ++i) {
            CollisionPart *part = &group->parts[i];
            if ((part->mask & query_sphere->mask) && part->geometry) {
                sphere_moving(part->geometry);
            }
        }
    }
}

void sphere_geometry(Geometry *geometry)
{
    unsigned i;
    Vec3 *vertices = geometry->vertices;
    Face *face = geometry->faces;
    unsigned count = geometry->face_count;
    for (i = 0; i < count; ++i, ++face) {
        if ((query_sphere->mask & face->mask) &&
            bounds_overlap(sphere_bounds, &face->bounds)) {
            collision_tag = face->tag;
            sphere_face(vertices, face);
        }
    }
}

void sphere_moving(MovingGeometry *geometry)
{
    unsigned i;
    Vec3 *current_vertices, *previous_vertices;
    Face *face;
    unsigned count;
    if (geometry->current_vertex_buffer) {
        current_vertices = geometry->vertices[1];
        previous_vertices = geometry->vertices[0];
    } else {
        current_vertices = geometry->vertices[0];
        previous_vertices = geometry->vertices[1];
    }
    count = geometry->face_count;
    face = geometry->faces;
    for (i = 0; i < count; ++i, ++face) {
        if ((query_sphere->mask & face->mask) &&
            bounds_overlap(sphere_bounds, &face->bounds)) {
            collision_tag = face->tag;
            sphere_moving_face(current_vertices, previous_vertices, face);
        }
    }
}
