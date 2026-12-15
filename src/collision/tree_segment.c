#include "collision/strip.h"

void segment_nodes(CollisionNode *node)
{
    while (node) {
        if (node->mask & query_segment->mask) {
            if (node->type == COLLISION_NODE_GEOMETRY) {
                segment_geometry(node->child);
            } else if (node->type == COLLISION_NODE_BRANCH) {
                if (bounds_overlap(segment_bounds, &node->bounds) &&
                    segment_overlaps(segment_start, segment_end,
                                     &node->bounds)) {
                    segment_nodes(node->child);
                }
            } else {
                for (;;) {
                }
            }
        }
        node = node->next;
    }
}

void segment_group(CollisionGroup *group)
{
    unsigned i;
    if (bounds_overlap(segment_bounds, &group->bounds) &&
        segment_overlaps(segment_start, segment_end, &group->bounds)) {
        for (i = 0; i < group->count; ++i) {
            CollisionPart *part = &group->parts[i];
            if ((part->mask & query_segment->mask) && part->geometry) {
                segment_moving(part->geometry);
            }
        }
    }
}

void segment_geometry(Geometry *geometry)
{
    unsigned i;
    Vec3 *vertices = geometry->vertices;
    Face *face = geometry->faces;
    unsigned count = geometry->face_count;
    for (i = 0; i < count; ++i, ++face) {
        if ((query_segment->mask & face->mask) &&
            bounds_overlap(segment_bounds, &face->bounds) &&
            segment_overlaps(segment_start, segment_end, &face->bounds)) {
            collision_tag = face->tag;
            segment_face(vertices, face);
        }
    }
}

void segment_moving(MovingGeometry *geometry)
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
        if ((query_segment->mask & face->mask) &&
            bounds_overlap(segment_bounds, &face->bounds) &&
            segment_overlaps(segment_start, segment_end, &face->bounds)) {
            collision_tag = face->tag;
            segment_moving_face(current_vertices, previous_vertices, face);
        }
    }
}
