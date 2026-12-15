#include "collision/strip.h"

void capsule_nodes(CollisionNode *node)
{
    while (node) {
        if (node->mask & query_capsule->mask) {
            if (node->type == COLLISION_NODE_GEOMETRY) {
                capsule_geometry(node->child);
            } else if (node->type == COLLISION_NODE_BRANCH) {
                if (bounds_overlap(capsule_bounds, &node->bounds)) {
                    capsule_nodes(node->child);
                }
            } else {
                for (;;) {
                }
            }
        }
        node = node->next;
    }
}

void capsule_group(CollisionGroup *group)
{
    unsigned i;
    if (bounds_overlap(capsule_bounds, &group->bounds)) {
        for (i = 0; i < group->count; ++i) {
            CollisionPart *part = &group->parts[i];
            if ((part->mask & query_capsule->mask) && part->geometry) {
                capsule_moving(part->geometry);
            }
        }
    }
}

void capsule_geometry(Geometry *geometry)
{
    unsigned i;
    Vec3 *vertices = geometry->vertices;
    Face *face = geometry->faces;
    unsigned count = geometry->face_count;
    for (i = 0; i < count; ++i, ++face) {
        if ((query_capsule->mask & face->mask) &&
            bounds_overlap(capsule_bounds, &face->bounds)) {
            collision_tag = face->tag;
            capsule_face(vertices, face);
        }
    }
}

void capsule_moving(MovingGeometry *geometry)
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
        if ((query_capsule->mask & face->mask) &&
            bounds_overlap(capsule_bounds, &face->bounds)) {
            collision_tag = face->tag;
            capsule_moving_face(current_vertices, previous_vertices, face);
        }
    }
}
